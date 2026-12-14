// GMTextInput_Tools: fields that draw themselves, in plain GML over the extension's functions.
//
// The short way:
//     name_box = new TextInputBox(40, 40, 300, 36, { max_length: 16, placeholder: "Your name" }, function(_event, _box, _detail)
//     {
//         if (_event == TextInputEvent.Submit) start_game(_box.get_text());
//     });
//     name_box.step();       // Step event
//     name_box.draw();       // Draw GUI event
//     name_box.destroy();    // Clean Up event
//
// The other functions are for games that draw everything their own way.

/// @desc Creates a field with options by name, in a struct. All are optional: multiline, password, read_only, max_length, max_bytes,
///       filter, keyboard, return_key, capitals, autocorrect, autofill, no_learning, enter_submits, blur_on_submit, tab_stop,
///       accept_tab, wrap, align, text_direction, tab_width, undo_limit, word_moves, and allowed, blocked, mask_letter, text
/// @param {Struct} options
/// @param {Function} callback  function(event, field, detail) or undefined
/// @returns {Real} the field's number
function text_input_create_ext(_options, _callback = undefined)
{
    static _names = {
        multiline: TextInputOption.Multiline, password: TextInputOption.Password, read_only: TextInputOption.ReadOnly, max_length: TextInputOption.MaxLength,
        max_bytes: TextInputOption.MaxBytes, filter: TextInputOption.Filter, keyboard: TextInputOption.Keyboard, return_key: TextInputOption.ReturnKey,
        capitals: TextInputOption.Capitals, autocorrect: TextInputOption.Autocorrect, autofill: TextInputOption.Autofill, no_learning: TextInputOption.NoLearning,
        enter_submits: TextInputOption.EnterSubmits, blur_on_submit: TextInputOption.BlurOnSubmit, tab_stop: TextInputOption.TabStop, accept_tab: TextInputOption.AcceptTab,
        wrap: TextInputOption.Wrap, align: TextInputOption.Align, text_direction: TextInputOption.Direction, tab_width: TextInputOption.TabWidth,
        undo_limit: TextInputOption.UndoLimit, word_moves: TextInputOption.WordMoves
    };
    var _field = text_input_create(_callback);
    var _keys = struct_get_names(_options);
    for (var _i = 0; _i < array_length(_keys); _i++)
    {
        var _option = struct_get(_names, _keys[_i]);
        if (_option != undefined) text_input_set_option(_field, _option, real(struct_get(_options, _keys[_i])));
    }
    if (struct_exists(_options, "allowed") || struct_exists(_options, "blocked")) text_input_set_allowed(_field, _options[$ "allowed"] ?? "", _options[$ "blocked"] ?? "");
    if (struct_exists(_options, "mask_letter")) text_input_set_mask(_field, _options.mask_letter);
    if (struct_exists(_options, "text")) text_input_set_text(_field, _options.text, false);
    return _field;
}

/// @desc The extension's font for one of GameMaker's. Made the first time
/// @param {Asset.GMFont} font
/// @returns {Real}
function text_input_font_get(_font)
{
    return __text_input_font(_font).native;
}

/// @desc Pictures for letters that no font of GameMaker's can have: those after 65535, which are most emoji. They are drawn as high
///       as a line. sprites is a struct: { "😀": [spr_emoji, 0], "🎮": function(_x, _y, _size) { ... } }
/// @param {Asset.GMFont} font
/// @param {Struct} sprites
function text_input_font_set_sprites(_font, _sprites)
{
    __text_input_font(_font).sprites = _sprites;
}

// { native, glyphs, sprites }: glyphs is undefined when GameMaker can't say which letters the font has
function __text_input_font(_font, _again = false)
{
    static _fonts = {};
    var _key = $"f{real(_font)}", _known = struct_get(_fonts, _key);
    if (_known != undefined && !_again) return _known;
    var _was = draw_get_font();
    draw_set_font(_font);
    // does this font move letters closer together? Then couples of letters are measured too
    var _kerning = false, _tests = ["AV", "To", "Ty", "LT", "WA", "P."];
    for (var _i = 0; _i < array_length(_tests); _i++)
    {
        var _t = _tests[_i];
        if (abs(string_width(_t) - string_width(string_char_at(_t, 1)) - string_width(string_char_at(_t, 2))) > 0.01) _kerning = true;
    }
    var _line = string_height("Ag"), _info = font_get_info(_font);
    draw_set_font(_was);
    // a font made with font_add draws its letters as they are needed: its list is short, or not there
    var _glyphs = undefined;
    if (is_struct(_info) && is_struct(_info[$ "glyphs"]) && struct_names_count(_info.glyphs) > 60 && !(_info[$ "freetype"] ?? false)) _glyphs = _info.glyphs;
    _known = { native: text_input_font_create(_line, _kerning), glyphs: _glyphs, line: _line, sprites: _known == undefined ? undefined : _known.sprites };
    struct_set(_fonts, _key, _known);
    return _known;
}

/// @desc Measures the letters of a field that its font has no widths for yet. Call it after changes, before drawing
/// @param {Real} field
/// @param {Asset.GMFont} font
function text_input_measure(_field, _font)
{
    static _records = buffer_create(12 * 512, buffer_fixed, 1);
    var _known = __text_input_font(_font);
    if (text_input_set_font(_field, _known.native) == TextInputError.InvalidArgument) // text_input_shutdown took it away
    {
        _known = __text_input_font(_font, true);
        text_input_set_font(_field, _known.native);
    }
    var _native = _known.native, _glyphs = _known.glyphs, _sprites = _known.sprites;
    if (text_input_get_revision(_field) >= 0) return;
    var _was = draw_get_font();
    draw_set_font(_font);
    // a letter that isn't in the font is asked for again as "□", then as "?"
    repeat (6)
    {
        var _missing = text_input_get_missing(_field), _n = string_length(_missing) div 2;
        if (_n == 0) break;
        var _parts = [], _count = 0;
        string_foreach(_missing, method({ parts: _parts }, function(_letter) { array_push(parts, _letter); }));
        buffer_seek(_records, buffer_seek_start, 0);
        for (var _i = 0; _i < _n; _i++)
        {
            var _a = _parts[_i * 2], _b = _parts[_i * 2 + 1], _single = ord(_b) == 1, _w;
            if (!_single) _w = string_width(_a + _b) - string_width(_a) - string_width(_b);
            else if (ord(_a) > 65535 && _sprites != undefined && struct_exists(_sprites, _a)) _w = _known.line;
            else if (_glyphs != undefined) _w = struct_exists(_glyphs, _a) ? string_width(_a) : -1;
            else
            {
                _w = string_width(_a);
                if (_w <= 0) _w = -1;
            }
            buffer_write(_records, buffer_f32, ord(_a));
            buffer_write(_records, buffer_f32, _single ? 0 : ord(_b));
            buffer_write(_records, buffer_f32, _w);
            if (++_count == 512 || _i == _n - 1)
            {
                text_input_font_set_widths(_native, _records, 0, _count);
                buffer_seek(_records, buffer_seek_start, 0);
                _count = 0;
            }
        }
        if (text_input_get_revision(_field) >= 0) break;
    }
    draw_set_font(_was);
}

/// @desc How high a phone's keyboard is, in pixels of the GUI layer. 0 when it is closed
/// @returns {Real}
function text_input_keyboard_get_gui_height()
{
    // the GUI layer stands where the application surface does: there may be bars around it
    var _at = application_get_position(), _top = window_get_height() - text_input_keyboard_get_height();
    return clamp(_at[3] - _top, 0, _at[3] - _at[1]) * display_get_gui_height() / max(1, _at[3] - _at[1]);
}

/// @desc A field that draws itself and listens to the mouse or a finger.
///       options: those of text_input_create_ext, and: font, scale (of the letters), padding, placeholder, colors (a struct, see below),
///       space ("gui" or "room": where it is drawn), touch (fingers scroll and hold; default on phones), draw_box (false: only the text)
/// @param {Real} x
/// @param {Real} y
/// @param {Real} width
/// @param {Real} height
/// @param {Struct} options
/// @param {Function} callback  function(event, box, detail): event is a TextInputEvent
function TextInputBox(_x, _y, _w, _h, _options = {}, _callback = undefined) constructor
{
    static __boxes = [];

    x = _x;
    y = _y;
    w = _w;
    h = _h;
    font = _options[$ "font"] ?? draw_get_font();
    scale = _options[$ "scale"] ?? 1;
    padding = _options[$ "padding"] ?? 8;
    placeholder = _options[$ "placeholder"] ?? "";
    space = _options[$ "space"] ?? "gui";
    touch = _options[$ "touch"] ?? (os_type == os_android || os_type == os_ios);
    draw_box = _options[$ "draw_box"] ?? true;
    callback = _callback;
    colors = {
        text: c_white, placeholder: #7f8c99, back: #1b232c, border: #42505f, border_focus: #6fb7ff, selection: #2f6fb5, selected_text: c_white,
        caret: c_white, composition: #ffd166
    };
    if (struct_exists(_options, "colors")) struct_foreach(_options.colors, function(_name, _value) { struct_set(colors, _name, _value); });

    field = text_input_create_ext(_options, function(_event, _field, _detail)
    {
        if (_event == TextInputEvent.Change || _event == TextInputEvent.Selection || _event == TextInputEvent.Focus) __blink = current_time;
        if (callback != undefined) callback(_event, self, _detail);
    });

    __view = buffer_create(4096, buffer_fixed, 1);
    buffer_fill(__view, 0, buffer_u8, 0, 4096);
    __surface = -1;
    __drawn = undefined;       // the revision that the surface shows
    __caret = [0, 0, 1];
    __flags = 0;
    __content = [0, 0, 0, 0];  // scroll x, y, size of everything
    __blink = current_time;
    __press = 0;               // 0 nothing, 1 the mouse selects, 2 a finger is down, 3 it scrolls, 4 it selects
    __from = [0, 0, 0, 0, 0];  // where and when it came down, and the scrolling then
    array_push(__boxes, self);

    static get_text = function() { return text_input_get_text(field); };
    static set_text = function(_text, _keep_undo = false) { text_input_set_text(field, _text, _keep_undo); };
    static focus = function() { text_input_focus(field); };
    static blur = function() { if (is_focused()) text_input_blur(); };
    static is_focused = function() { return text_input_get_focus() == field; };
    static command = function(_command, _extend = false) { return text_input_command(field, _command, _extend); };
    static set_option = function(_option, _value) { return text_input_set_option(field, _option, _value); };
    static contains = function(_px, _py) { return _px >= x && _py >= y && _px < x + w && _py < y + h; };

    /// @desc Frees everything
    static destroy = function()
    {
        if (field == 0) return;
        callback = undefined;
        text_input_destroy(field);
        field = 0;
        if (surface_exists(__surface)) surface_free(__surface);
        buffer_delete(__view);
        var _i = array_get_index(__boxes, self);
        if (_i >= 0) array_delete(__boxes, _i, 1);
    };

    /// @desc [x, y] of the mouse, where the box is drawn
    static __mouse = function()
    {
        return space == "room" ? [mouse_x, mouse_y] : [device_mouse_x_to_gui(0), device_mouse_y_to_gui(0)];
    };

    /// @desc [x, y, scale x, scale y]: where the box's place is in the window
    static __window = function()
    {
        var _at = application_get_position(), _w, _h, _l = 0, _t = 0;
        if (space == "room")
        {
            var _camera = view_enabled ? view_camera[0] : -1;
            if (_camera != -1)
            {
                _l = camera_get_view_x(_camera);
                _t = camera_get_view_y(_camera);
                _w = camera_get_view_width(_camera);
                _h = camera_get_view_height(_camera);
            }
            else
            {
                _w = room_width;
                _h = room_height;
            }
        }
        else
        {
            _w = display_get_gui_width();
            _h = display_get_gui_height();
        }
        var _sx = (_at[2] - _at[0]) / max(1, _w), _sy = (_at[3] - _at[1]) / max(1, _h);
        return [_at[0] + (x + padding - _l) * _sx, _at[1] + (y + __top() - _t) * _sy, _sx * scale, _sy * scale];
    };

    // Above the text: one line stands in the middle by itself
    static __top = function() { return text_input_get_option(field, TextInputOption.Multiline) > 0 ? padding : 2; };

    /// @desc The mouse, the wheel and fingers. Call it in the Step event
    static step = function()
    {
        if (field == 0) return;
        var _m = __mouse(), _mx = _m[0], _my = _m[1], _inside = contains(_mx, _my), _top = __top();
        var _tx = (_mx - x - padding) / scale, _ty = (_my - y - _top) / scale;
        if (device_mouse_check_button_pressed(0, mb_left))
        {
            if (_inside)
            {
                __from = [_mx, _my, current_time, __content[0], __content[1]];
                __press = touch ? 2 : 1;
                if (!touch) text_input_pointer(field, TextInputPointer.Press, _tx, _ty, keyboard_check(vk_shift));
            }
            else if (is_focused())
            {
                // another box takes the focus by itself, and a phone's keyboard can stay open
                var _other = false;
                for (var _i = 0; _i < array_length(__boxes); _i++) if (__boxes[_i] != self && __boxes[_i].contains(_mx, _my)) _other = true;
                if (!_other) text_input_blur();
            }
        }
        else if (__press > 0 && device_mouse_check_button(0, mb_left))
        {
            var _dx = _mx - __from[0], _dy = _my - __from[1];
            if (__press == 1 || __press == 4) text_input_pointer(field, TextInputPointer.Drag, _tx, _ty, true);
            else if (__press == 2)
            {
                if (point_distance(0, 0, _dx, _dy) > 12) __press = 3;
                else if (current_time - __from[2] > 450)
                {
                    // held: the word under the finger, and what it goes over
                    repeat (2) text_input_pointer(field, TextInputPointer.Press, _tx, _ty, false);
                    __press = 4;
                }
            }
            if (__press == 3) text_input_scroll_to(field, max(0, __from[3] - _dx / scale), max(0, __from[4] - _dy / scale));
        }
        else if (__press > 0)
        {
            if (__press == 2) text_input_pointer(field, TextInputPointer.Press, _tx, _ty, false); // a short touch
            text_input_pointer(field, TextInputPointer.Release, _tx, _ty, false);
            __press = 0;
        }
        if (_inside)
        {
            var _wheel = mouse_wheel_down() - mouse_wheel_up();
            if (_wheel != 0) text_input_scroll_to(field, __content[0], max(0, __content[1] + _wheel * 3 * string_height_of()));
        }
    };

    /// @desc One line's height, in the font's pixels
    static string_height_of = function() { return __caret[2]; };

    // Reads what must be drawn and paints it on the surface
    static __paint = function(_tw, _th)
    {
        var _need = text_input_get_view(field, __view, 0);
        if (_need > buffer_get_size(__view))
        {
            var _size = ceil(_need * 1.5);
            buffer_delete(__view);
            __view = buffer_create(_size, buffer_fixed, 1);
            buffer_fill(__view, 0, buffer_u8, 0, _size);
            _need = text_input_get_view(field, __view, 0);
        }
        if (_need <= 0) return;
        if (os_browser != browser_not_a_browser) buffer_set_used_size(__view, _need);
        var _b = __view;
        buffer_seek(_b, buffer_seek_start, 0);
        __caret[0] = buffer_read(_b, buffer_f32);
        __caret[1] = buffer_read(_b, buffer_f32);
        __caret[2] = buffer_read(_b, buffer_f32);
        for (var _i = 0; _i < 4; _i++) __content[_i] = buffer_read(_b, buffer_f32);
        __flags = buffer_read(_b, buffer_u32);
        var _sprites = __text_input_font(font).sprites;
        var _marks = buffer_read(_b, buffer_u32), _lines = buffer_read(_b, buffer_u32), _chunks = buffer_read(_b, buffer_u32);

        if (!surface_exists(__surface) || surface_get_width(__surface) != _tw || surface_get_height(__surface) != _th)
        {
            if (surface_exists(__surface)) surface_free(__surface);
            __surface = surface_create(_tw, _th);
        }
        surface_set_target(__surface);
        draw_clear_alpha(c_black, 0);
        var _blend = gpu_get_blendmode_ext_sepalpha();
        gpu_set_blendmode_ext_sepalpha(bm_src_alpha, bm_inv_src_alpha, bm_one, bm_inv_src_alpha);
        draw_set_color(colors.selection);
        repeat (_marks)
        {
            var _mx = buffer_read(_b, buffer_f32), _my = buffer_read(_b, buffer_f32), _mw = buffer_read(_b, buffer_f32);
            draw_rectangle(_mx, _my, _mx + _mw - 1, _my + __caret[2] - 1, false);
        }
        draw_set_color(colors.composition);
        repeat (_lines)
        {
            var _lx = buffer_read(_b, buffer_f32), _ly = buffer_read(_b, buffer_f32), _lw = buffer_read(_b, buffer_f32), _style = buffer_read(_b, buffer_u32);
            // a line with a width: a rectangle of one pixel isn't drawn everywhere
            draw_line_width(_lx + 1, _ly - 2, _lx + _lw - 1, _ly - 2, _style == TextInputClause.Target ? 3 : 1.5);
        }
        repeat (_chunks)
        {
            var _cx = buffer_read(_b, buffer_f32), _cy = buffer_read(_b, buffer_f32), _selected = buffer_read(_b, buffer_u32), _text = buffer_read(_b, buffer_string);
            draw_set_color(_selected ? colors.selected_text : colors.text);
            if (_sprites != undefined && ord(_text) > 65535)
            {
                // a letter with a picture comes alone
                var _picture = struct_get(_sprites, _text);
                if (is_array(_picture)) draw_sprite_stretched(_picture[0], _picture[1], _cx, _cy, __caret[2], __caret[2]);
                else if (_picture != undefined) _picture(_cx, _cy, __caret[2]);
            }
            else draw_text(_cx, _cy, _text);
        }
        gpu_set_blendmode_ext_sepalpha(_blend);
        surface_reset_target();
    };

    /// @desc Call it in the Draw GUI event, or in Draw with space: "room"
    static draw = function()
    {
        if (field == 0) return;
        var _color = draw_get_color(), _alpha = draw_get_alpha(), _font = draw_get_font(), _halign = draw_get_halign(), _valign = draw_get_valign();
        var _focused = is_focused(), _top = __top();
        var _tw = max(1, floor((w - 2 * padding) / scale)), _th = max(1, floor((h - 2 * _top) / scale));
        draw_set_font(font);
        draw_set_halign(fa_left);
        draw_set_valign(fa_top);
        text_input_set_size(field, _tw, _th);
        text_input_measure(field, font);
        var _at = __window();
        text_input_set_place(field, _at[0], _at[1], _at[2], _at[3], window_get_width(), window_get_height());
        var _revision = text_input_get_revision(field);
        if (_revision != __drawn || !surface_exists(__surface))
        {
            draw_set_alpha(1);
            __paint(_tw, _th);
            __drawn = _revision;
            draw_set_alpha(_alpha);
        }

        if (draw_box)
        {
            draw_set_color(colors.back);
            draw_rectangle(x, y, x + w - 1, y + h - 1, false);
            draw_set_color(_focused ? colors.border_focus : colors.border);
            draw_rectangle(x, y, x + w - 1, y + h - 1, true);
            if (_focused) draw_rectangle(x + 1, y + 1, x + w - 2, y + h - 2, true);
        }
        var _ox = x + padding, _oy = y + _top;
        if ((__flags & 4) && placeholder != "")
        {
            draw_set_color(colors.placeholder);
            draw_text_transformed(_ox + (_focused ? 4 : 0), _oy + __caret[1] * scale, placeholder, scale, scale, 0);
        }
        if (surface_exists(__surface))
        {
            // its colours are already multiplied by its alpha
            var _blend = gpu_get_blendmode_ext_sepalpha();
            gpu_set_blendmode_ext(bm_one, bm_inv_src_alpha);
            var _c = round(255 * _alpha);
            draw_surface_ext(__surface, _ox, _oy, scale, scale, 0, make_color_rgb(_c, _c, _c), _alpha);
            gpu_set_blendmode_ext_sepalpha(_blend);
        }
        if (_focused && (__flags & 32) && ((current_time - __blink) mod 1060) < 530)
        {
            draw_set_color(colors.caret);
            var _cx = _ox + __caret[0] * scale, _cy = max(_oy, _oy + __caret[1] * scale), _ce = min(_oy + _th * scale, _oy + (__caret[1] + __caret[2]) * scale);
            draw_rectangle(_cx, _cy + 1, _cx + max(1, round(1.5 * scale)), _ce - 2, false);
        }
        if (__content[3] > _th + 1 && text_input_get_option(field, TextInputOption.Multiline) > 0)
        {
            // where one is in a long text
            var _room = h - 8, _bar = max(16, _room * _th / __content[3]), _by = y + 4 + (_room - _bar) * __content[1] / max(1, __content[3] - _th);
            draw_set_color(colors.border);
            draw_rectangle(x + w - 6, _by, x + w - 4, _by + _bar, false);
        }
        draw_set_color(_color);
        draw_set_alpha(_alpha);
        draw_set_font(_font);
        draw_set_halign(_halign);
        draw_set_valign(_valign);
    };
}
