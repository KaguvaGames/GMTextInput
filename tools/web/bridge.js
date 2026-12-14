/* GMTextInput for HTML5: the C++ of the native platforms compiled to WebAssembly, plus this glue.
 * Made by tools/web/make_web.py: edit tools/web/bridge.js or the C++ sources, not GMTextInput.js.
 *
 * GameMaker's functions pass numbers, strings, and ArrayBuffers (buffer_get_address). Numbers go straight in. Arguments
 * packed by extgen are copied into WebAssembly's memory, results out of it. For the game's own buffers the C++ says which
 * bytes it reads and writes (gmti_reading, gmti_written).
 *
 * "The element" below is an invisible <input> or <textarea> that holds the focused field's text: browsers give input methods, the
 * phone's keyboard, autofill and the clipboard only to those.
 *
 * Contains SheenBidi, Copyright (C) 2014-2025 Muhammad Tayyab Akram, Apache License 2.0 (the full text is in the extension's LICENSE).
 */
var GMTextInput_wasm = (function () {
    'use strict';
    var RET = 8192; // bytes copied back for a returned struct: more than the largest one
    var E = null, u8 = null, dv = null, error = '';
    var events = 0, eventsSize = 0;
    var args = 0, argsSize = 0, ret = 0, texts = [];
    var pool = [], queued = 0; // [address, capacity, ArrayBuffer, size] for each buffer of the coming call
    var enc = new TextEncoder(), dec = new TextDecoder('utf-8');

    function mem() {
        if (u8 === null || u8.buffer !== E.memory.buffer) { u8 = new Uint8Array(E.memory.buffer); dv = new DataView(E.memory.buffer); }
        return u8;
    }
    function find(p) {
        for (var i = 0; i < queued; i++) { var r = pool[i]; if (p >= r[0] && p <= r[0] + r[3]) return r; }
        return null;
    }
    function string(p) {
        var m = mem(), e = p;
        while (m[e] !== 0) e++;
        return e === p ? '' : dec.decode(m.subarray(p, e));
    }
    // What the module needs from JavaScript
    function runtime(memory, hooks) {
        var dec = new TextDecoder('utf-8');
        function clock() { return typeof performance !== 'undefined' ? performance.now() : Date.now(); }
        var known = {
            emscripten_get_now: clock,
            clock_time_get: function (id, precision, out) { new DataView(memory()).setBigUint64(out, BigInt(Math.round(clock() * 1e6)), true); return 0; },
            fd_write: function (fd, iov, n, out) {
                var m = memory(), dv = new DataView(m), s = '', total = 0;
                for (var i = 0; i < n; i++) { var p = dv.getUint32(iov + i * 8, true), l = dv.getUint32(iov + i * 8 + 4, true); s += dec.decode(new Uint8Array(m, p, l)); total += l; }
                dv.setUint32(out, total, true); if (s.trim() !== '') console.log('GMTextInput: ' + s); return 0;
            },
            proc_exit: function (c) { throw new Error('GMTextInput: the WebAssembly module stopped with code ' + c); }
        };
        for (var k in hooks) known[k] = hooks[k];
        // Everything else the C library names (files, environment...) is never used: 52 is "not supported"
        return function (module) {
            var o = {};
            WebAssembly.Module.imports(module).forEach(function (i) {
                if (!o[i.module]) o[i.module] = {};
                if (i.kind === 'function') o[i.module][i.name] = known[i.name] || function () { return 52; };
            });
            return o;
        };
    }

    // =================================================================================================================
    // The element
    // =================================================================================================================
    var el = null, kinds = {}, active = false, quiet = 0, composing = false, compAt = 0, compText = '', down = {}, lastText = '', lastFrom = 0, lastTo = 0;
    var options = null, scratch = 0, scratchSize = 0, windowW = 0, windowH = 0, toCopy = null, keyboardHeight = 0, touchAt = null;
    var apple = typeof navigator !== 'undefined' && /Mac|iP(hone|ad|od)/.test(navigator.platform || '');
    var touch = typeof navigator !== 'undefined' && (navigator.maxTouchPoints > 0);
    var MULTILINE = 0, PASSWORD = 1, READONLY = 2, KEYBOARD = 6, RETURN = 7, CAPITALS = 8, AUTOCORRECT = 9, AUTOFILL = 10;
    var KEYS = { Backspace: 8, Tab: 9, Enter: 13, Escape: 27, PageUp: 33, PageDown: 34, End: 35, Home: 36, ArrowLeft: 37, ArrowUp: 38, ArrowRight: 39, ArrowDown: 40, Insert: 45, Delete: 46 };

    function canvas() { return document.getElementById('canvas') || document.querySelector('canvas'); }
    // f(address, bytes, ...more) with a text in the module's memory. The C++ overwrites it
    function withText(f, s) {
        var b = enc.encode(s), n = b.length, more = Array.prototype.slice.call(arguments, 2);
        if (scratchSize < b.length + 1) { if (scratch) E.free(scratch); scratchSize = b.length * 2 + 256; scratch = E.malloc(scratchSize); }
        mem().set(b, scratch);
        b.fill(0);
        f.apply(null, [scratch, n].concat(more));
    }
    // The element -> the field
    function tell() {
        if (!active || quiet || E === null) return;
        var from = el.selectionStart, to = el.selectionEnd, back = el.selectionDirection === 'backward';
        lastText = el.value; lastFrom = from; lastTo = to;
        var a = composing ? compAt : 0, b = composing ? compAt + compText.length : 0;
        if (composing) back = false;
        withText(E.gmti_web_mirror, lastText, back ? to : from, back ? from : to, a, b);
    }
    function make(tag) {
        var e = document.createElement(tag), s = e.style;
        if (tag === 'input') e.type = 'text'; else e.wrap = 'off';
        e.tabIndex = -1; e.spellcheck = false;
        e.setAttribute('aria-label', 'Text'); e.setAttribute('data-gmtextinput', '');
        // 16 px: iPhones zoom in on anything smaller
        s.cssText = 'position:fixed;left:0;top:0;width:16px;height:20px;margin:0;padding:0;border:0;outline:0;opacity:0;z-index:-1;font:16px sans-serif;' +
            'resize:none;overflow:hidden;white-space:pre;background:transparent;color:transparent;caret-color:transparent;pointer-events:none;appearance:none;transform:none;';
        e.addEventListener('keydown', keydown);
        e.addEventListener('keyup', function (ev) {
            // the game hears of a key that went down before the field had the focus
            if (down[ev.code]) { ev.stopPropagation(); delete down[ev.code]; }
        });
        e.addEventListener('keypress', function (ev) { ev.stopPropagation(); });
        e.addEventListener('beforeinput', function (ev) {
            if (ev.inputType === 'historyUndo' || ev.inputType === 'historyRedo') { ev.preventDefault(); E.gmti_web_command(ev.inputType === 'historyUndo' ? 23 : 24); }
        });
        e.addEventListener('compositionstart', function () {
            if (quiet) return;
            composing = true; compAt = el.selectionStart; compText = '';
        });
        e.addEventListener('compositionupdate', function (ev) { if (!quiet) compText = ev.data || ''; });
        e.addEventListener('compositionend', function () {
            if (quiet || !composing) return;
            composing = false; compText = '';
            tell();
        });
        e.addEventListener('input', function () { if (!quiet) tell(); });
        e.addEventListener('copy', function (ev) { carry(ev, false); });
        e.addEventListener('cut', function (ev) { carry(ev, true); });
        e.addEventListener('paste', function (ev) {
            ev.preventDefault();
            var s = ev.clipboardData ? ev.clipboardData.getData('text/plain') : '';
            if (active && s) withText(E.gmti_web_typed, s);
        });
        e.addEventListener('blur', function () {
            if (quiet || !active) return;
            // another program or frame: the browser gives the focus back by itself. Else the player closed the keyboard, or went elsewhere in the page
            setTimeout(function () { if (active && document.hasFocus() && document.activeElement !== el) E.gmti_web_lost(); }, 0);
        });
        document.body.appendChild(e);
        return e;
    }
    function carry(ev, cut) {
        var s = toCopy;
        if (s === null) {
            var p = active ? E.gmti_web_selected() : 0;
            if (!p) { ev.preventDefault(); return; }
            s = string(p);
        }
        ev.preventDefault();
        if (ev.clipboardData) ev.clipboardData.setData('text/plain', s);
        if (cut && toCopy === null) E.gmti_web_command(22);
    }
    function keydown(ev) {
        if (!active) return;
        ev.stopPropagation();
        if (ev.code) down[ev.code] = true;
        if (ev.isComposing || composing || ev.keyCode === 229) return; // the input method's
        var key = KEYS[ev.key] || 0;
        if (!key && (ev.ctrlKey || ev.metaKey)) key = /^[a-z]$/i.test(ev.key) ? ev.key.toUpperCase().charCodeAt(0) : /^Key[A-Z]$/.test(ev.code) ? ev.code.charCodeAt(3) : 0;
        if (!key) return;
        if (E.gmti_web_key(key, (ev.shiftKey ? 1 : 0) | (ev.ctrlKey ? 2 : 0) | (ev.altKey ? 4 : 0) | (ev.metaKey ? 8 : 0), apple ? 1 : 0, 1) === 1) ev.preventDefault();
    }
    function setOptions(p) {
        var m = new Int32Array(E.memory.buffer, p, 22);
        options = Array.prototype.slice.call(m);
        var want = options[MULTILINE] && !options[PASSWORD] ? 'textarea' : 'input';
        var next = kinds[want] || (kinds[want] = make(want));
        if (want === 'input') {
            var type = options[PASSWORD] ? 'password' : 'text';
            if (next.type !== type) next.type = type;
        }
        next.readOnly = !!options[READONLY];
        next.inputMode = ['text', 'email', 'url', 'numeric', 'decimal', 'tel', 'search', 'text'][options[KEYBOARD]] || 'text';
        next.enterKeyHint = [options[MULTILINE] ? 'enter' : 'done', 'done', 'go', 'next', 'search', 'send'][options[RETURN]] || 'done';
        next.autocapitalize = options[PASSWORD] || options[KEYBOARD] === 1 || options[KEYBOARD] === 2 ? 'none' : ['none', 'words', 'sentences', 'characters'][options[CAPITALS]] || 'none';
        var corrects = options[PASSWORD] ? 2 : options[AUTOCORRECT]; // 0: as the player has set it
        if (corrects) next.setAttribute('autocorrect', corrects === 1 ? 'on' : 'off'); else next.removeAttribute('autocorrect');
        next.spellcheck = corrects !== 2;
        next.setAttribute('autocomplete', ['off', 'username', 'current-password', 'new-password', 'email', 'one-time-code', 'name', 'given-name', 'family-name', 'tel',
            'street-address', 'address-level2', 'postal-code', 'country-name'][options[AUTOFILL]] || 'off');
        return next;
    }
    function quietly(f) { quiet++; try { f(); } finally { quiet--; } }
    function update(what, textAt, anchor, caret, optionsAt) {
        var s = string(textAt);
        if (what & 6 || el === null) {
            var next = setOptions(optionsAt);
            if (next !== el) {
                var old = el;
                el = next; composing = false;
                if (active && !(what & 4)) what |= 4;
                if (old) quietly(function () { old.value = ''; });
                what |= 1;
            }
        }
        if (!active && !(what & 4)) return;
        if (what & 4) active = true;
        quietly(function () {
            if (what & 1) {
                if (composing) { composing = false; compText = ''; el.blur(); what |= 4; } // only that ends it in every browser
                if (el.value !== s) el.value = s;
                try { el.setSelectionRange(Math.min(anchor, caret), Math.max(anchor, caret), caret < anchor ? 'backward' : 'forward'); } catch (e) { /* this element can't */ }
                lastText = el.value; lastFrom = el.selectionStart; lastTo = el.selectionEnd;
            }
            if (what & 4 && document.activeElement !== el) el.focus({ preventScroll: true });
        });
    }
    // Window pixels -> the page's
    function place(x, y, h, ww, wh) {
        windowW = ww; windowH = wh;
        var c = canvas();
        if (!el || !c) return;
        var r = c.getBoundingClientRect(), sx = ww > 0 ? r.width / ww : 1, sy = wh > 0 ? r.height / wh : 1;
        // inside the page, so that no browser scrolls to it
        el.style.left = Math.max(0, Math.min(innerWidth - 20, r.left + x * sx)) + 'px';
        el.style.top = Math.max(0, Math.min(innerHeight - 24, r.top + y * sy)) + 'px';
        el.style.height = el.style.lineHeight = Math.max(8, h * sy) + 'px';
    }
    function blur() {
        if (!el || !active) return;
        active = composing = false;
        lastText = '';
        quietly(function () { el.value = ''; el.blur(); });
        var c = canvas();
        if (c && c.tabIndex >= 0) c.focus({ preventScroll: true });
    }
    function copy(s) {
        if (navigator.clipboard && navigator.clipboard.writeText) { navigator.clipboard.writeText(s).catch(function () { oldCopy(s); }); return 1; }
        return oldCopy(s);
    }
    function oldCopy(s) {
        var done = false;
        toCopy = s;
        try { done = document.execCommand('copy'); } catch (e) { done = false; }
        toCopy = null;
        return done ? 1 : 0;
    }
    function paste() {
        if (!navigator.clipboard || !navigator.clipboard.readText) return 0;
        navigator.clipboard.readText().then(function (s) { if (active && s) withText(E.gmti_web_typed, s); }, function (e) { console.warn('GMTextInput: the browser did not allow reading the clipboard (' + e.name + ')'); });
        return 1;
    }
    function keyboard(show) {
        if (!touch || !el || !active) return touch ? 1 : 0;
        el.inputMode = show ? ['text', 'email', 'url', 'numeric', 'decimal', 'tel', 'search', 'text'][options[KEYBOARD]] : 'none';
        if (show && keyboardHeight > 0) return 1;
        // it only opens for something that gets the focus
        quietly(function () { el.blur(); el.focus({ preventScroll: true }); });
        return 1;
    }
    function toWindow(x, y) {
        var c = canvas(), r = c.getBoundingClientRect();
        return [(x - r.left) * (windowW || c.width) / r.width, (y - r.top) * (windowH || c.height) / r.height];
    }
    function listen() {
        if (typeof document === 'undefined') return;
        document.addEventListener('selectionchange', function () {
            if (!active || quiet || document.activeElement !== el) return;
            if (el.value === lastText && el.selectionStart === lastFrom && el.selectionEnd === lastTo) return;
            tell(); // a phone's keyboard moves the caret too
        });
        // a click on the game doesn't take the focus from the element
        window.addEventListener('mousedown', function (ev) { if (active && ev.target === canvas()) ev.preventDefault(); }, true);
        window.addEventListener('touchstart', function (ev) { var t = ev.changedTouches[0]; touchAt = ev.touches.length === 1 ? [t.clientX, t.clientY] : null; }, { capture: true, passive: true });
        window.addEventListener('touchend', function (ev) {
            var t = ev.changedTouches[0], c = canvas();
            if (!touchAt || !c || ev.target !== c || Math.hypot(t.clientX - touchAt[0], t.clientY - touchAt[1]) > 12) return;
            var p = toWindow(t.clientX, t.clientY);
            E.gmti_web_touch(p[0], p[1]);
        }, { capture: true, passive: true });
        var v = window.visualViewport;
        if (v && touch) {
            var changed = function () {
                var h = window.innerHeight - v.height * v.scale, c = canvas();
                h = h > 100 ? h : 0; // less is the browser's own bar
                if (h === keyboardHeight || !c) return;
                keyboardHeight = h;
                // how much of the game it covers, in the window's pixels
                var r = c.getBoundingClientRect();
                E.gmti_web_keyboard(h > 0 ? 1 : 0, h > 0 ? Math.max(0, r.bottom - v.offsetTop - v.height) * (windowH || c.height) / r.height : 0);
            };
            v.addEventListener('resize', changed);
            v.addEventListener('scroll', changed);
        }
    }
    // Tests: the events that a browser sends
    function testText(s) {
        if (!active) return 0;
        for (var ch of s) { // one letter at a time
            if (el.readOnly) break;
            el.setRangeText(ch, el.selectionStart, el.selectionEnd, 'end');
            el.dispatchEvent(new InputEvent('input', { data: ch, inputType: 'insertText', bubbles: true }));
        }
        return 1;
    }
    function testCompose(s, caret, commit) {
        if (!active || el.readOnly) return 0;
        if (!composing) el.dispatchEvent(new CompositionEvent('compositionstart', { data: '' }));
        var from = compAt, to = compText ? compAt + compText.length : el.selectionEnd;
        el.dispatchEvent(new CompositionEvent('compositionupdate', { data: s }));
        el.setRangeText(s, from, to, 'end');
        if (!commit) el.setSelectionRange(from + caret, from + caret);
        el.dispatchEvent(new InputEvent('input', { data: s, inputType: 'insertCompositionText', isComposing: true, bubbles: true }));
        if (commit) el.dispatchEvent(new CompositionEvent('compositionend', { data: s }));
        return 1;
    }

    var imports = runtime(function () { return E.memory.buffer; }, {
        gmti_reading: function (p, n) { var r = find(p); if (r) mem().set(new Uint8Array(r[2], p - r[0], n), p); },
        gmti_written: function (p, n) { var r = find(p); if (r) new Uint8Array(r[2], p - r[0], n).set(mem().subarray(p, p + n)); },
        gmti_js_update: update, gmti_js_place: place, gmti_js_blur: blur, gmti_js_paste: paste, gmti_js_keyboard: keyboard,
        gmti_js_copy: function (p) { return copy(string(p)); },
        gmti_js_touch: function () { return touch ? 1 : 0; },
        gmti_js_text: function (p) { return testText(string(p)); },
        gmti_js_compose: function (p, caret, commit) { return testCompose(string(p), caret, commit); },
        emscripten_notify_memory_growth: function () { u8 = null; }
    });
    function start(instance) {
        E = instance.exports;
        if (E._initialize) E._initialize();
        ret = E.malloc(RET);
        listen();
    }
    function bytes(b64) {
        var s = atob(b64), b = new Uint8Array(s.length);
        for (var i = 0; i < s.length; i++) b[i] = s.charCodeAt(i);
        return b;
    }
    // Raw deflate (RFC 1951). The browser's own DecompressionStream can't be waited for, and the game starts right away
    function inflate(src, size) {
        var out = new Uint8Array(size), o = 0, i = 0, hold = 0, have = 0;
        function bits(n) {
            while (have < n) { hold |= src[i++] << have; have += 8; }
            var v = hold & ((1 << n) - 1);
            hold >>>= n; have -= n;
            return v;
        }
        function tree(lengths) {
            var count = new Uint16Array(16), next = new Uint16Array(16), symbols = new Uint16Array(lengths.length), k;
            for (k = 0; k < lengths.length; k++) count[lengths[k]]++;
            count[0] = 0;
            for (k = 1; k < 16; k++) next[k] = next[k - 1] + count[k - 1];
            for (k = 0; k < lengths.length; k++) if (lengths[k]) symbols[next[lengths[k]]++] = k;
            return { count: count, symbols: symbols };
        }
        function symbol(t) {
            var code = 0, first = 0, index = 0;
            for (var n = 1; n < 16; n++) {
                if (have === 0) { hold = src[i++]; have = 8; }
                code |= hold & 1; hold >>>= 1; have--;
                var c = t.count[n];
                if (code - c < first) return t.symbols[index + code - first];
                index += c; first = (first + c) << 1; code <<= 1;
            }
            throw new Error('damaged data');
        }
        var lenBase = [3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258];
        var lenBits = [0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0];
        var order = [16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15];
        var last, type, lit, dist, k;
        do {
            last = bits(1); type = bits(2);
            if (type === 0) {
                hold = have = 0;
                var n = src[i] | src[i + 1] << 8; i += 4;
                out.set(src.subarray(i, i + n), o); o += n; i += n;
                continue;
            }
            if (type === 1) {
                var f = new Uint8Array(288);
                f.fill(8, 0, 144); f.fill(9, 144, 256); f.fill(7, 256, 280); f.fill(8, 280, 288);
                lit = tree(f); dist = tree(new Uint8Array(30).fill(5));
            } else {
                var nl = bits(5) + 257, nd = bits(5) + 1, nc = bits(4) + 4, cl = new Uint8Array(19), all = new Uint8Array(nl + nd);
                for (k = 0; k < nc; k++) cl[order[k]] = bits(3);
                var ct = tree(cl);
                for (k = 0; k < nl + nd;) {
                    var s = symbol(ct);
                    if (s < 16) all[k++] = s;
                    else { var v = s === 16 ? all[k - 1] : 0, r = s === 16 ? 3 + bits(2) : s === 17 ? 3 + bits(3) : 11 + bits(7); while (r--) all[k++] = v; }
                }
                lit = tree(all.subarray(0, nl)); dist = tree(all.subarray(nl));
            }
            for (;;) {
                var y = symbol(lit);
                if (y < 256) { out[o++] = y; continue; }
                if (y === 256) break;
                var len = lenBase[y - 257] + bits(lenBits[y - 257]), d = symbol(dist);
                var eb = d < 4 ? 0 : (d >> 1) - 1, back = d < 4 ? d + 1 : ((2 + (d & 1)) << eb) + 1 + bits(eb);
                while (len--) { out[o] = out[o - back]; o++; }
            }
        } while (!last);
        if (o !== size) throw new Error('damaged data');
        return out;
    }
    function failed(e) { error = String(e); console.error('GMTextInput: WebAssembly did not start (' + error + '). It needs a browser of 2023 or later.'); }
    function load(b64, size) {
        if (typeof WebAssembly === 'undefined') { failed('no WebAssembly'); return; }
        var code;
        try { code = inflate(bytes(b64), size); } catch (e) { failed(e); return; }
        try {
            var m = new WebAssembly.Module(code);
            start(new WebAssembly.Instance(m, imports(m)));
        } catch (e) {
            // Some browsers refuse to compile on the main thread: the functions work a moment later
            WebAssembly.compile(code).then(function (m) { return WebAssembly.instantiate(m, imports(m)).then(start); }).catch(failed);
        }
    }

    return {
        load: load,
        // GameMaker's numbers; an instance id or another reference is an object here: { type, value }
        num: function (v) { return typeof v === 'number' ? v : v !== null && typeof v === 'object' && typeof v.value === 'number' ? v.value : Number(v); },
        ready: function () { return E !== null; },
        exports: function () { return E; },
        queue: function (ab, size) {
            if (E === null) return 0;
            size = Math.min(size, ab.byteLength);
            var r = pool[queued];
            if (!r) r = pool[queued] = [0, 0, null, 0];
            if (r[1] < size || r[0] === 0) {
                if (r[0]) E.free(r[0]);
                r[1] = Math.max(size + (size >> 1), 4096);
                r[0] = E.malloc(r[1]);
            }
            r[2] = ab; r[3] = size;
            queued++;
            E.__EXT_NATIVE__GMTextInput_queue_buffer(r[0], size);
            return 1;
        },
        // f(args, length[, result, length]): a packed call
        packed: function (f, ab, n, rab, rn) {
            if (argsSize < n || args === 0) { if (args) E.free(args); argsSize = Math.max(n * 2, 4096); args = E.malloc(argsSize); }
            mem().set(new Uint8Array(ab, 0, n), args);
            try {
                var v = rab ? f(args, n, ret, rn) : f(args, n);
                if (rab) this.result(rab, rn);
                return v;
            } finally {
                while (queued > 0) pool[--queued][2] = null;
            }
        },
        // the callbacks that wait: n bytes, or less than 0 when they need a larger buffer
        events: function (ab, size) {
            if (E === null) return 0;
            if (size > eventsSize) { if (events) E.free(events); eventsSize = size; events = E.malloc(size); }
            var n = E.__EXT_NATIVE__GMTextInput_invocation_handler(events, size);
            if (n > 0) new Uint8Array(ab, 0, n).set(mem().subarray(events, events + n));
            return n;
        },
        ret: function () { return ret; },
        result: function (ab, n) { n = Math.min(n, RET, ab.byteLength); new Uint8Array(ab, 0, n).set(mem().subarray(ret, ret + n)); },
        string: string,
        // k: which argument it is. Each has memory of its own, so one call can take several texts
        text: function (s, k) {
            var b = enc.encode(s === undefined || s === null ? '' : String(s)), x = texts[k] || (texts[k] = { p: 0, size: 0 });
            if (x.size <= b.length) { if (x.p) E.free(x.p); x.size = b.length * 2 + 64; x.p = E.malloc(x.size); }
            var m = mem(); m.set(b, x.p); m[x.p + b.length] = 0;
            return x.p;
        }
    };
})();

