// The demo's four pages. Each has step(), draw() and clean(), and autoplay(): what the autotest types before it takes a picture
#macro DEMO_W 1280
#macro DEMO_H 720
#macro DEMO_AUTOTEST false

/// While the demo tests itself, on somebody's own phone too: no offer to save the test's password, and the keyboard learns no words
function demo_quiet(_options)
{
    if (!global.ti_autotest) return _options;
    _options.no_learning = true;
    if (variable_struct_exists(_options, "autofill")) _options.autofill = TextInputAutofill.None;
    return _options;
}

function demo_text(_x, _y, _text, _color = c_white, _scale = 1)
{
    draw_set_color(_color);
    draw_text_transformed(_x, _y, _text, _scale, _scale, 0);
    draw_set_color(c_white);
}

/// A button. Returns true when it is pressed
function demo_button(_x, _y, _w, _h, _label, _color = #2f6fb5)
{
    var _mx = device_mouse_x_to_gui(0), _my = device_mouse_y_to_gui(0), _over = point_in_rectangle(_mx, _my, _x, _y, _x + _w - 1, _y + _h - 1);
    draw_set_color(_over ? merge_color(_color, c_white, 0.2) : _color);
    draw_roundrect_ext(_x, _y, _x + _w - 1, _y + _h - 1, 8, 8, false);
    demo_text(_x + (_w - string_width(_label)) / 2, _y + (_h - 24) / 2, _label);
    return _over && device_mouse_check_button_pressed(0, mb_left);
}

/// The emoji's pictures, for the fields and for demo_line
function demo_pictures()
{
    static _pictures = undefined;
    if (_pictures == undefined)
    {
        _pictures = {};
        string_foreach(demo_emoji(), method({ into: _pictures }, function(_letter, _at)
        {
            struct_set(into, _letter, method({ index: _at - 1 }, function(_x, _y, _size) { demo_draw_emoji(index, _x, _y, _size); }));
        }));
        text_input_font_set_sprites(fnt_ti_demo, _pictures);
    }
    return _pictures;
}

/// A line of any text: from right to left too, and with emoji. Returns its width. draw: false only measures
function demo_line(_x, _y, _text, _draw = true)
{
    var _state = { x: _x, y: _y, draw: _draw, pictures: demo_pictures(), plain: "" };
    static _flush = function(_s)
    {
        if (_s.draw) draw_text(_s.x, _s.y, _s.plain);
        _s.x += string_width(_s.plain);
        _s.plain = "";
    };
    string_foreach(text_input_get_visual(_text, TextInputDirection.Auto), method({ s: _state, flush: _flush }, function(_letter)
    {
        var _picture = ord(_letter) > 65535 ? struct_get(s.pictures, _letter) : undefined;
        if (_picture == undefined) { s.plain += _letter; return; }
        flush(s);
        if (s.draw) _picture(s.x, s.y, 24);
        s.x += 24;
    }));
    _flush(_state);
    return _state.x - _x;
}

/// Chat: Enter sends, Up brings back the last message, several lines with Shift+Enter
function DemoChat() constructor
{
    lines = [];
    static add = function(_who, _text)
    {
        // rows of at most 600 pixels
        var _rows = [], _row = "", _wide = 40;
        for (var _i = 1; _i <= string_length(_text); _i++)
        {
            var _letter = string_char_at(_text, _i);
            if (_letter == "\n" || string_width(_row + _letter) > 600) { array_push(_rows, _row); _row = ""; }
            if (_letter != "\n") _row += _letter;
        }
        array_push(_rows, _row);
        for (var _i = 0; _i < array_length(_rows); _i++) _wide = max(_wide, demo_line(0, 0, _rows[_i], false));
        array_push(lines, { who: _who, rows: _rows, wide: _wide });
    };
    add("Aiko", "こんにちは! 日本語も入力できます。😊");
    add("Minjun", "안녕하세요, 한국어 입력도 됩니다.");
    add("Li", "大家好,中文也可以。");
    add("Noa", "שלום abc 123 עולם");
    add("Omar", "مرحبا بالعالم 🎮");
    lift = 0;
    last = "";
    box = new TextInputBox(290, 620, 780, 60, demo_quiet({
        multiline: true, enter_submits: true, max_length: 300, placeholder: "Write a message", font: fnt_ti_demo, return_key: TextInputReturnKey.Send,
        capitals: TextInputCapitals.Sentences, tab_stop: 1
    }), function(_event, _box, _detail)
    {
        if (_event == TextInputEvent.Submit) send();
        if (_event == TextInputEvent.Above && _box.get_text() == "") _box.set_text(last, true);
    });
    static send = function()
    {
        var _text = string_trim(box.get_text());
        if (_text == "") return;
        add("You", _text);
        last = _text;
        box.set_text("");
    };
    static step = function()
    {
        // the box goes up with a phone's keyboard
        lift += (max(0, text_input_keyboard_get_gui_height() - (DEMO_H - 620 - 60 - 8)) - lift) * 0.3;
        box.y = 620 - lift;
        box.step();
    };
    static draw = function()
    {
        demo_text(290, 64, "Chat", c_white, 1.5);
        var _y = box.y - 16;
        for (var _i = array_length(lines) - 1; _i >= 0 && _y > 120; _i--)
        {
            var _l = lines[_i];
            _y -= 24 * array_length(_l.rows) + 12;
            draw_set_color(_l.who == "You" ? #24527a : #26313d);
            draw_roundrect_ext(390, _y, 390 + _l.wide + 24, _y + 24 * array_length(_l.rows) + 6, 10, 10, false);
            demo_text(290, _y + 3, _l.who, #8fb8d8);
            for (var _k = 0; _k < array_length(_l.rows); _k++) demo_line(402, _y + 3 + _k * 24, _l.rows[_k]);
        }
        box.draw();
        if (demo_button(1084, box.y, 110, 60, "Send")) send();
        var _emoji = demo_button(1204, box.y, 44, 60, "", #3b4957);
        demo_draw_emoji(0, 1212, box.y + 16, 28);
        if (_emoji) { box.focus(); text_input_show_emoji_picker(); }
        var _c = text_input_get_composition(box.field);
        demo_text(290, box.y + 64, _c != undefined ? $"composing {_c.length} letters" : $"{text_input_get_length(box.field)} / 300", #7f8c99);
    };
    static clean = function() { box.destroy(); };
    static autoplay = function(_n)
    {
        if (_n == 5) box.focus();
        if (_n == 15) text_input_simulate_text("東京は");
        if (_n == 25) text_input_simulate_composition("にほんご", 4, 0, 0, false);
        if (_n == 35) text_input_simulate_composition("日本語入力", 5, 3, 2, false);
        return _n > 50;
    };
}

/// Name entry, as at a game's start or beside a high score
function DemoName() constructor
{
    name = "";
    box = new TextInputBox(440, 300, 400, 60, demo_quiet({
        max_length: 12, placeholder: "Your name", font: fnt_ti_demo, scale: 1.6, return_key: TextInputReturnKey.Done, blur_on_submit: true, blocked: "<>&\"'",
        capitals: TextInputCapitals.Words, autocorrect: 2, align: TextInputAlign.Center
    }), function(_event, _box, _detail)
    {
        if (_event == TextInputEvent.Submit) name = _box.get_text();
        if (_event == TextInputEvent.Refused) shake = 12;
    });
    shake = 0;
    static step = function()
    {
        shake = max(0, shake - 1);
        box.x = 440 + sin(shake * 1.3) * shake * 0.6;
        box.step();
    };
    static draw = function()
    {
        demo_text(440, 180, "Who are you?", c_white, 2);
        demo_text(440, 240, "12 letters of any language, without < > & and quotes", #7f8c99);
        box.draw();
        if (demo_button(540, 390, 200, 48, "Start")) { name = box.get_text(); box.blur(); }
        if (name != "") demo_text(440, 480, $"Welcome, {name}!", #ffd166, 1.6);
    };
    static clean = function() { box.destroy(); };
    static autoplay = function(_n)
    {
        if (_n == 5) box.focus();
        if (_n == 15) text_input_simulate_text("Zoë 한글 日本");
        if (_n == 25) text_input_simulate_key(vk_enter, 0);
        if (_n == 35) { box.focus(); box.command(TextInputCommand.SelectWord); }
        return _n > 50;
    };
}

/// Sign-in: Tab goes on, phones offer saved passwords, the password is never copied or kept by the demo
function DemoSignIn() constructor
{
    message = "";
    check = false;
    static __listen = function(_event, _box, _detail)
    {
        if (_event != TextInputEvent.Submit) return;
        if (_box == boxes[0]) boxes[1].focus();
        else if (_box == boxes[1]) boxes[2].focus();
        else sign_in();
    };
    var _o = { font: fnt_ti_demo, tab_stop: 1, keyboard: TextInputKeyboard.Email, autofill: TextInputAutofill.Username, return_key: TextInputReturnKey.Next, placeholder: "name@example.com", autocorrect: 2 };
    var _p = { font: fnt_ti_demo, tab_stop: 2, password: true, autofill: TextInputAutofill.Password, return_key: TextInputReturnKey.Next, placeholder: "Password" };
    var _q = { font: fnt_ti_demo, tab_stop: 3, filter: TextInputFilter.Digits, max_length: 6, keyboard: TextInputKeyboard.Number, autofill: TextInputAutofill.OneTimeCode, return_key: TextInputReturnKey.Go, placeholder: "6 digits" };
    boxes = [new TextInputBox(440, 210, 400, 40, demo_quiet(_o), __listen), new TextInputBox(440, 300, 400, 40, demo_quiet(_p), __listen), new TextInputBox(440, 390, 160, 40, demo_quiet(_q), __listen)];
    static sign_in = function()
    {
        if (string_pos("@", boxes[0].get_text()) == 0) message = "That isn't an email address";
        else if (text_input_get_length(boxes[1].field) < 4) message = "The password is too short";
        else if (text_input_get_length(boxes[2].field) < 6) message = "The code has 6 digits";
        else
        {
            message = "Signed in (not really: this is a demo)";
            text_input_blur();
        }
    };
    static step = function() { array_foreach(boxes, function(_b) { _b.step(); }); };
    static draw = function()
    {
        demo_text(440, 110, "Sign in", c_white, 2);
        demo_text(440, 182, "Email", #8fb8d8);
        demo_text(440, 272, "Password", #8fb8d8);
        demo_text(440, 362, "Code", #8fb8d8);
        array_foreach(boxes, function(_b) { _b.draw(); });
        if (demo_button(850, 300, 90, 40, check ? "Hide" : "Show", #3b4957)) { check = !check; boxes[1].set_option(TextInputOption.Password, !check); }
        if (demo_button(440, 460, 400, 48, "Sign in")) sign_in();
        demo_text(440, 530, message, #ffd166);
    };
    static clean = function() { array_foreach(boxes, function(_b) { _b.destroy(); }); };
    static autoplay = function(_n)
    {
        if (_n == 5) boxes[0].focus();
        if (_n == 12) text_input_simulate_text("player@example.com");
        if (_n == 20) text_input_simulate_key(vk_tab, 0);
        if (_n == 28) text_input_simulate_text("not a password");
        if (_n == 36) text_input_simulate_key(vk_tab, 0);
        if (_n == 44) text_input_simulate_text("12a345");
        return _n > 60;
    };
}

/// Notes: more text than fits, with scrolling, undo and all the keys
function DemoNotes() constructor
{
    box = new TextInputBox(120, 110, 1040, 520, demo_quiet({ multiline: true, accept_tab: true, tab_width: 8, font: fnt_ti_demo, placeholder: "Notes", padding: 12, capitals: TextInputCapitals.Sentences }));
    var _text = "Notes\n\nThis page has a longer text. Arrows, Home and End, Page Up and Page Down, words with Ctrl (Option on a Mac), selections with Shift or the mouse: "
        + "two clicks take a word, three a paragraph. Ctrl+Z undoes, Ctrl+Y redoes.\n\n"
        + "\tTabs stand\tin columns\n\tand so\tdo these\n\n"
        + "吾輩は猫である。名前はまだ無い。どこで生れたかとんと見当がつかぬ。何でも薄暗いじめじめした所でニャーニャー泣いていた事だけは記憶している。\n\n"
        + "모든 인간은 태어날 때부터 자유로우며 그 존엄과 권리에 있어 동등하다.\n\n"
        + "人人生而自由,在尊严和权利上一律平等。他们赋有理性和良心,并应以兄弟关系的精神相对待。\n\n"
        + "كل الناس يولدون أحرارا متساوين في الكرامة والحقوق, 1948.\n\nכל בני האדם נולדו בני חורין ושווים בערכם ובזכויותיהם (סעיף 1).\n\n"
        + "Žluťoučký kůň · Ünïcödé · Быстрая лиса · Γειά σου · Việt Nam · 😀👍🎮\n\n";
    for (var _i = 1; _i <= 40; _i++) _text += $"{_i}. Another line of this long list.\n";
    box.set_text(_text);
    static step = function() { box.step(); };
    static draw = function()
    {
        demo_text(120, 64, "Notes", c_white, 1.5);
        box.draw();
        var _c = [["Undo", TextInputCommand.Undo], ["Redo", TextInputCommand.Redo], ["Cut", TextInputCommand.Cut], ["Copy", TextInputCommand.Copy], ["Paste", TextInputCommand.Paste], ["All", TextInputCommand.SelectAll]];
        for (var _i = 0; _i < array_length(_c); _i++) if (demo_button(120 + _i * 110, 646, 100, 40, _c[_i][0], #3b4957)) { box.focus(); box.command(_c[_i][1]); }
        demo_text(800, 654, $"{text_input_get_line_count(box.field)} lines, letter {text_input_get_caret(box.field)} of {text_input_get_length(box.field)}", #7f8c99);
    };
    static clean = function() { box.destroy(); };
    static autoplay = function(_n)
    {
        if (_n == 5) { box.focus(); text_input_set_selection(box.field, 60, 60); text_input_scroll_to(box.field, 0, 0); }
        if (_n == 12) repeat (2) text_input_simulate_key(vk_down, 1);
        return _n > 30;
    };
}
