// The autotest. Steps run one after the other: what is typed goes through the platform's own way in, and the field hears of it a
// little later, so most steps wait until something is true.

function tt_start()
{
    global.tt_state = { passed: 0, failed: 0, lines: [], done: false, part: "", steps: [], at: 0, frames: 0, heard: [], field: 0, other: 0, font: -1, box: undefined, keep: undefined, keyboards: 0 };
    tt_general();
    tt_editing();
    tt_rules();
    tt_typing();
    tt_composing();
    tt_keys();
    tt_secrets();
    tt_layout();
    tt_boxes();
    tt_end();
}

function tt_ok(_ok, _what)
{
    var _t = global.tt_state;
    if (_ok) _t.passed++;
    else
    {
        _t.failed++;
        array_push(_t.lines, $"FAILED {_t.part}: {_what}");
        show_debug_message($"TI: FAILED {_t.part}: {_what}");
    }
}
function tt_same(_is, _should, _what)
{
    var _ok = is_real(_is) && is_real(_should) ? abs(_is - _should) < 0.01 : _is == _should;
    tt_ok(_ok, _ok ? _what : $"{_what}: '{_is}' instead of '{_should}'");
}
function tt_do(_function) { array_push(global.tt_state.steps, { run: _function, what: "" }); }
function tt_part(_name) { tt_do(method({ n: _name }, function() { array_push(global.tt_state.lines, $"{n}"); global.tt_state.part = n; })); }
/// Waits up to 5 seconds until the function returns true
function tt_wait(_what, _function) { array_push(global.tt_state.steps, { run: _function, what: _what }); }
function tt_wait_text(_text) { tt_wait($"the text becomes '{_text}'", method({ w: _text }, function() { return text_input_get_text(global.tt_state.field) == w; })); }
/// Waits for an event of the first field, or with a detail
function tt_wait_event(_event, _detail = undefined)
{
    tt_wait($"event {_event} {_detail ?? ""}", method({ e: _event, d: _detail }, function()
    {
        var _h = global.tt_state.heard;
        for (var _i = 0; _i < array_length(_h); _i++) if (_h[_i][0] == e && (d == undefined || _h[_i][2] == d)) return true;
        return false;
    }));
}

function tt_step()
{
    var _t = global.tt_state;
    if (_t.done) exit;
    var _until = current_time + 12;
    while (_t.at < array_length(_t.steps) && current_time < _until)
    {
        var _s = _t.steps[_t.at];
        if (_s.what == "") _s.run();
        else if (!_s.run())
        {
            if (++_t.frames < 300) exit;
            tt_ok(false, $"{_s.what} (it is '{text_input_get_text(_t.field)}')");
        }
        else tt_ok(true, _s.what);
        _t.frames = 0;
        _t.at++;
    }
    if (_t.at >= array_length(_t.steps)) { _t.done = true; array_push(_t.lines, "done"); }
}

function tt_draw()
{
    var _t = global.tt_state;
    if (_t.box != undefined) _t.box.draw();
}

function tt_new(_options = {})
{
    var _t = global.tt_state;
    if (_t.field != 0) text_input_destroy(_t.field);
    _t.heard = [];
    _options.no_learning = true; // a phone's keyboard learns no words from the test
    _t.field = text_input_create_ext(_options, function(_event, _field, _detail) { array_push(global.tt_state.heard, [_event, _field, _detail]); });
    text_input_set_size(_t.field, 200, 24);
    return _t.field;
}
function tt_text() { return text_input_get_text(global.tt_state.field); }
function tt_caret() { return text_input_get_caret(global.tt_state.field); }
/// Ctrl, or Cmd on Apple's machines
function tt_ctrl() { return os_type == os_macosx || os_type == os_ios ? 8 : 2; }

// =====================================================================================================================

function tt_general()
{
    tt_part("general");
    tt_do(function()
    {
        tt_ok(string_length(text_input_get_version()) >= 5, "version");
        tt_ok(text_input_is_ready(), "ready");
        var _i = text_input_get_info();
        tt_ok(is_struct(_i), "info");
        array_push(global.tt_state.lines, $"  {_i.backend}, method '{_i.method}', composes {_i.composes}, keyboard on the screen {_i.virtual_keyboard}, blocks keys {_i.blocks_keys}, emoji picker {_i.emoji_picker}, autofill {_i.autofill}");
        tt_ok(_i.backend != "", "its name");
        tt_same(text_input_get_focus(), 0, "no focus");
        tt_same(text_input_set_text(12345, "a", false), TextInputError.InvalidField, "no such field");
        tt_same(text_input_get_text(12345), "", "no such field");
        tt_same(text_input_get_caret(12345), TextInputError.InvalidField, "no such field");
        tt_ok(text_input_get_composition(12345) == undefined, "no such field");
        tt_ok(text_input_get_rect(12345, 0) == undefined, "no such field");
        tt_same(text_input_blur(), TextInputError.NotFocused, "nothing to blur");
        tt_same(text_input_simulate_text("a"), TextInputError.NotFocused, "nobody to type for");
        tt_same(text_input_keyboard_show(true), TextInputError.NotFocused, "no field for a keyboard");
        var _a = text_input_create(), _b = text_input_create();
        tt_ok(_a > 0 && _b > 0 && _a != _b, "two fields");
        tt_ok(text_input_exists(_a), "exists");
        tt_same(text_input_destroy(_a), TextInputError.Ok, "destroy");
        tt_ok(!text_input_exists(_a) && text_input_exists(_b), "only that one");
        tt_same(text_input_destroy(_a), TextInputError.InvalidField, "only once");
        text_input_destroy(_b);
    });
}

function tt_editing()
{
    tt_part("editing");
    tt_do(function()
    {
        var _f = tt_new();
        text_input_set_text(_f, "Hello wörld 日本 😀", false);
        tt_same(tt_text(), "Hello wörld 日本 😀", "text in and out");
        tt_same(text_input_get_length(_f), 16, "length in characters");
        tt_same(text_input_get_length(_f), string_length(tt_text()), "as string_length counts");
        tt_same(tt_caret(), 16, "the caret is at the end");
        tt_same(text_input_get_text_part(_f, 6, 11), "wörld", "a part");
        text_input_set_selection(_f, 6, 11);
        tt_same(text_input_get_selected_text(_f), "wörld", "selected text");
        tt_same(text_input_insert(_f, "moon"), TextInputError.Ok, "insert");
        tt_same(tt_text(), "Hello moon 日本 😀", "in place of the selection");
        tt_same(tt_caret(), 10, "the caret is behind it");
        tt_ok(text_input_can_undo(_f), "can undo");
        text_input_command(_f, TextInputCommand.Undo, false);
        tt_same(tt_text(), "Hello wörld 日本 😀", "undo");
        tt_same(text_input_get_anchor(_f), 6, "undo selects again");
        tt_ok(text_input_can_redo(_f), "can redo");
        text_input_command(_f, TextInputCommand.Redo, false);
        tt_same(tt_text(), "Hello moon 日本 😀", "redo");
        text_input_clear_undo(_f);
        tt_ok(!text_input_can_undo(_f), "undo is forgotten");
        text_input_command(_f, TextInputCommand.SelectAll, false);
        tt_same(text_input_get_anchor(_f), 0, "select all");
        text_input_command(_f, TextInputCommand.DeleteSelection, false);
        tt_same(tt_text(), "", "delete all");
        text_input_set_text(_f, "one two three", true);
        text_input_command(_f, TextInputCommand.WordLeft, false);
        tt_same(tt_caret(), 8, "a word to the left");
        text_input_command(_f, TextInputCommand.WordLeft, true);
        tt_same(text_input_get_selected_text(_f), "two ", "a word more, selected");
        text_input_command(_f, TextInputCommand.DeleteWordBack, false);
        tt_same(tt_text(), "one three", "deleted");
        text_input_command(_f, TextInputCommand.Start, false);
        text_input_command(_f, TextInputCommand.DeleteWordForward, false);
        tt_ok(tt_text() == "three" || tt_text() == " three", "a word forward");
        text_input_command(_f, TextInputCommand.End, false);
        text_input_command(_f, TextInputCommand.DeleteBack, false);
        tt_ok(string_count("e", tt_text()) == 1, "a letter back");
        text_input_set_text(_f, "a👨‍👩‍👧b", false);
        text_input_command(_f, TextInputCommand.Left, false);
        text_input_command(_f, TextInputCommand.DeleteBack, false);
        tt_same(tt_text(), "ab", "a family is one letter");
        tt_same(text_input_command(_f, 99, false), TextInputError.InvalidArgument, "no such command");
        text_input_set_text(_f, string_repeat("long text ", 10000), false);
        tt_same(string_length(tt_text()), 100000, "a long text");
        text_input_set_text(_f, "x", false);
    });
    tt_wait_event(TextInputEvent.Change, 1);
    tt_do(function()
    {
        var _h = global.tt_state.heard, _all = true;
        for (var _i = 0; _i < array_length(_h); _i++) if (_h[_i][1] != global.tt_state.field) _all = false;
        tt_ok(_all && array_length(_h) > 10, "events come with their field");
    });
}

function tt_rules()
{
    tt_part("filters and limits");
    tt_do(function()
    {
        var _try = function(_options, _typed) { var _f = tt_new(_options); text_input_insert(_f, _typed); return tt_text(); };
        tt_same(_try({ filter: TextInputFilter.Digits }, "1a2-3"), "123", "digits");
        tt_same(_try({ filter: TextInputFilter.Integer }, "-1a2-3"), "-123", "an integer");
        tt_same(_try({ filter: TextInputFilter.Decimal }, "-1.5.2,3"), "-1.523", "a decimal number");
        tt_same(_try({ filter: TextInputFilter.Letters }, "aé1 日!"), "aé日", "letters");
        tt_same(_try({ filter: TextInputFilter.Alphanumeric }, "aé1 日!"), "aé1日", "letters and digits");
        tt_same(_try({ filter: TextInputFilter.Ascii }, "aé1 日!"), "a1 !", "ASCII");
        tt_same(_try({ filter: TextInputFilter.Identifier }, "User_1 é!"), "User_1", "an identifier");
        tt_same(_try({ filter: TextInputFilter.Digits, allowed: "#" }, "#1a"), "#1", "a digit or #");
        tt_same(_try({ blocked: "<>" }, "<b>"), "b", "blocked letters");
        tt_same(_try({ max_length: 3 }, "日本語です"), "日本語", "the longest");
        tt_same(_try({ max_bytes: 8 }, "日本語です"), "日本", "the most bytes");
        tt_same(_try({}, "a\nb\tc"), "a b c", "one line");
        tt_same(_try({ multiline: true }, "a\nb\tc"), "a\nb\tc", "several lines");
        tt_same(_try({ read_only: true, text: "fixed" }, "x"), "fixed", "read only");
        tt_same(text_input_command(global.tt_state.field, TextInputCommand.DeleteBack, false), TextInputError.NotAllowed, "read only");
        var _f = tt_new({ max_length: 2 });
        tt_same(text_input_get_option(_f, TextInputOption.MaxLength), 2, "an option");
        tt_same(text_input_set_option(_f, 99, 0), TextInputError.InvalidArgument, "no such option");
        text_input_insert(_f, "abc");
    });
    tt_wait_event(TextInputEvent.Refused, TextInputRefusal.TooLong);
    tt_do(function() { var _f = tt_new({ filter: TextInputFilter.Digits }); text_input_insert(_f, "a"); });
    tt_wait_event(TextInputEvent.Refused, TextInputRefusal.Filtered);
}

// Through the platform: the same way in as the keyboard's
function tt_typing()
{
    tt_part("typing");
    tt_do(function() { text_input_focus(tt_new()); });
    tt_wait_event(TextInputEvent.Focus);
    tt_do(function()
    {
        tt_same(text_input_get_focus(), global.tt_state.field, "it has the focus");
        tt_same(text_input_simulate_text("Hi"), TextInputError.Ok, "typing");
    });
    tt_wait_text("Hi");
    tt_do(function() { text_input_simulate_text(" é ñ ß Ж"); });
    tt_wait_text("Hi é ñ ß Ж");
    tt_do(function() { text_input_simulate_text(" 日本語 한국어"); });
    tt_wait_text("Hi é ñ ß Ж 日本語 한국어");
    tt_do(function() { text_input_simulate_text("😀"); });
    tt_wait_text("Hi é ñ ß Ж 日本語 한국어😀");
    tt_do(function() { text_input_set_selection(global.tt_state.field, 0, 2); });
    tt_do(function() { text_input_simulate_text("שלום"); });
    tt_wait_text("שלום é ñ ß Ж 日本語 한국어😀");
    tt_do(function() { tt_same(tt_caret(), 4, "the caret is behind what was typed"); });
    tt_do(function() { text_input_set_text(global.tt_state.field, "", false); text_input_set_option(global.tt_state.field, TextInputOption.MaxLength, 3); text_input_simulate_text("abcde"); });
    tt_wait_text("abc");
    tt_wait_event(TextInputEvent.Refused, TextInputRefusal.TooLong);
    tt_do(function() { text_input_simulate_text("f"); });
    tt_do(function() { text_input_set_option(global.tt_state.field, TextInputOption.MaxLength, 0); text_input_set_text(global.tt_state.field, "new", false); });
    tt_do(function() { text_input_simulate_text("er"); });
    tt_wait_text("newer");
}

function tt_composing()
{
    tt_part("composition");
    tt_do(function() { var _f = tt_new({ text: "[]" }); text_input_focus(_f); text_input_set_selection(_f, 1, 1); });
    tt_wait_event(TextInputEvent.Focus);
    tt_do(function() { tt_same(text_input_simulate_composition("に", 1, 0, 0, false), TextInputError.Ok, "composing"); });
    tt_wait_text("[に]");
    tt_wait_event(TextInputEvent.Composition, 1);
    tt_do(function()
    {
        var _c = text_input_get_composition(global.tt_state.field);
        tt_ok(is_struct(_c), "there is a composition");
        if (is_struct(_c))
        {
            tt_same(_c.start, 1, "its start");
            tt_same(_c.length, 1, "its length");
            tt_same(_c.text, "に", "its text");
        }
        text_input_simulate_composition("にほんご", 2, 0, 0, false);
    });
    tt_wait_text("[にほんご]");
    tt_do(function()
    {
        var _c = text_input_get_composition(global.tt_state.field);
        if (is_struct(_c)) tt_ok(_c.caret == 2 || _c.caret == 4, "the caret in it"); // some platforms only know its end
        text_input_simulate_composition("日本語入力", 5, 3, 2, false);
    });
    tt_wait_text("[日本語入力]");
    tt_do(function()
    {
        // Android and browsers don't tell which part is being chosen
        var _c = text_input_get_composition(global.tt_state.field);
        tt_ok(is_struct(_c), "still composing");
        if (is_struct(_c) && _c.clauses > 1)
        {
            var _k = text_input_get_clause(global.tt_state.field, 1);
            tt_same(_k.start, 3, "the part being chosen");
            tt_same(_k.length, 2, "its length");
            tt_same(_k.style, TextInputClause.Target, "its mark");
            array_push(global.tt_state.lines, "  clauses arrive");
        }
        tt_ok(text_input_get_clause(global.tt_state.field, 99) == undefined, "no such part");
        text_input_simulate_composition("日本語入力", 5, 0, 0, true);
    });
    tt_wait("the composition ends", function() { return text_input_get_composition(global.tt_state.field) == undefined; });
    tt_wait_text("[日本語入力]");
    tt_wait_event(TextInputEvent.Composition, 0);
    tt_do(function()
    {
        tt_same(tt_caret(), 6, "the caret is behind it");
        text_input_command(global.tt_state.field, TextInputCommand.Undo, false);
        tt_same(tt_text(), "[]", "one step of undo for all of it");
        text_input_command(global.tt_state.field, TextInputCommand.Redo, false);
        tt_same(tt_text(), "[日本語入力]", "and redo");
    });
    // Korean: a syllable grows, then the next one starts
    tt_do(function() { text_input_set_text(global.tt_state.field, "", false); text_input_simulate_composition("ㅎ", 1, 0, 0, false); });
    tt_wait_text("ㅎ");
    tt_do(function() { text_input_simulate_composition("하", 1, 0, 0, false); });
    tt_wait_text("하");
    tt_do(function() { text_input_simulate_composition("한", 1, 0, 0, true); });
    tt_wait_text("한");
    tt_wait("the syllable is done", function() { return text_input_get_composition(global.tt_state.field) == undefined; });
    tt_do(function() { text_input_simulate_composition("그", 1, 0, 0, false); });
    tt_wait_text("한그");
    // the game ends it
    tt_do(function()
    {
        tt_same(text_input_finish_composition(global.tt_state.field, true), TextInputError.Ok, "the game ends it");
        tt_ok(text_input_get_composition(global.tt_state.field) == undefined, "it ended");
        tt_same(tt_text(), "한그", "the text stays");
    });
    tt_do(function() { text_input_simulate_composition("x", 1, 0, 0, false); });
    tt_wait_text("한그x");
    tt_do(function() { text_input_finish_composition(global.tt_state.field, false); tt_same(tt_text(), "한그", "the game cancels it"); });
    // an accent that waits for its letter, and the focus goes
    tt_do(function() { text_input_simulate_composition("´", 1, 0, 0, false); });
    tt_wait_text("한그´");
    tt_do(function() { text_input_simulate_composition("é", 1, 0, 0, true); });
    tt_wait_text("한그é");
    tt_do(function() { text_input_simulate_composition("abc", 3, 0, 0, false); });
    tt_wait_text("한그éabc");
    tt_do(function()
    {
        text_input_blur();
        tt_same(text_input_get_focus(), 0, "no focus");
        tt_same(tt_text(), "한그éabc", "what was composed stays when the focus goes");
        tt_ok(text_input_get_composition(global.tt_state.field) == undefined, "but isn't composed any more");
    });
    tt_wait_event(TextInputEvent.Blur);
    // a letter of two halves in a browser, and a caret behind it
    tt_do(function() { var _f = tt_new(); text_input_focus(_f); });
    tt_wait_event(TextInputEvent.Focus);
    tt_do(function() { text_input_simulate_composition("a😀b", 2, 0, 0, false); });
    tt_wait_text("a😀b");
    tt_wait("the caret of the composition", function() { var _c = text_input_get_composition(global.tt_state.field); return is_struct(_c) && _c.length == 3 && _c.caret == 2; });
    tt_do(function() { text_input_simulate_composition("👍", 1, 0, 0, true); });
    tt_wait_text("👍");
}

function tt_keys()
{
    tt_part("keys");
    tt_do(function()
    {
        var _t = global.tt_state;
        _t.other = text_input_create_ext({ tab_stop: 2, text: "second", no_learning: true });
        text_input_focus(tt_new({ tab_stop: 1 }));
    });
    tt_wait_event(TextInputEvent.Focus);
    tt_do(function() { text_input_simulate_text("one two"); });
    tt_wait_text("one two");
    tt_do(function() { tt_same(text_input_simulate_key(vk_left, 0), TextInputError.Ok, "a key"); });
    tt_wait("Left", function() { return tt_caret() == 6; });
    tt_do(function() { text_input_simulate_key(vk_home, 1); });
    tt_wait("Shift+Home", function() { return text_input_get_selected_text(global.tt_state.field) == "one tw"; });
    tt_do(function() { text_input_simulate_key(vk_backspace, 0); });
    tt_wait_text("o");
    tt_do(function() { text_input_simulate_key(ord("Z"), tt_ctrl()); });
    tt_wait_text("one two");
    tt_do(function() { text_input_simulate_key(ord("A"), tt_ctrl()); });
    tt_wait("Ctrl+A", function() { return text_input_get_selected_text(global.tt_state.field) == "one two"; });
    // The system's clipboard. Not in an Android build that tests itself: that one runs on somebody's own phone, and the test
    // would replace or read what they copied. Its emulator ran this part (December 2026)
    if (os_type == os_android && DEMO_AUTOTEST)
    {
        tt_do(function() { array_push(global.tt_state.lines, "  the system's clipboard: not tried in this build"); text_input_simulate_key(vk_home, 0); });
        tt_wait("Home", function() { return text_input_get_selected_text(global.tt_state.field) == "" && tt_caret() == 0; });
        tt_do(function() { text_input_simulate_key(vk_delete, 0); });
    }
    else
    {
        tt_do(function() { global.tt_state.keep = os_browser == browser_not_a_browser && os_type != os_ios && clipboard_has_text() ? clipboard_get_text() : undefined; text_input_simulate_key(ord("C"), tt_ctrl()); });
        tt_do(function() { text_input_simulate_key(vk_end, 0); });
        tt_wait("End", function() { return text_input_get_selected_text(global.tt_state.field) == "" && tt_caret() == 7; });
        tt_do(function() { text_input_simulate_key(ord("V"), tt_ctrl()); });
        tt_wait_text("one twoone two");
        tt_do(function() { text_input_set_selection(global.tt_state.field, 0, 7); text_input_simulate_key(ord("X"), tt_ctrl()); });
        tt_wait_text("one two");
        tt_do(function() { if (is_string(global.tt_state.keep)) clipboard_set_text(global.tt_state.keep); text_input_simulate_key(vk_delete, 0); });
    }
    tt_wait_text("ne two");
    tt_do(function() { text_input_simulate_key(vk_enter, 0); });
    tt_wait_event(TextInputEvent.Submit);
    tt_do(function() { tt_same(tt_text(), "ne two", "Enter isn't text"); text_input_simulate_key(vk_up, 0); });
    tt_wait_event(TextInputEvent.Above);
    tt_do(function() { text_input_simulate_key(vk_tab, 0); });
    tt_wait_event(TextInputEvent.Next, undefined);
    tt_wait("Tab goes on", function() { return text_input_get_focus() == global.tt_state.other; });
    tt_do(function() { tt_same(text_input_get_selected_text(global.tt_state.other), "second", "and selects what is there"); });
    tt_do(function() { text_input_simulate_key(vk_tab, 1); });
    tt_wait("Shift+Tab goes back", function() { return text_input_get_focus() == global.tt_state.field; });
    tt_do(function() { text_input_set_option(global.tt_state.field, TextInputOption.Multiline, 1); text_input_simulate_key(vk_end, 0); });
    tt_do(function() { text_input_simulate_key(vk_enter, 0); });
    tt_wait_text("ne two\n");
    tt_do(function() { text_input_simulate_text("x"); });
    tt_wait_text("ne two\nx");
    tt_do(function() { text_input_simulate_key(vk_escape, 0); });
    tt_wait_event(TextInputEvent.Cancel);
    tt_wait("Escape takes the focus away", function() { return text_input_get_focus() == 0; });
    tt_do(function() { text_input_destroy(global.tt_state.other); global.tt_state.other = 0; });
}

function tt_secrets()
{
    tt_part("passwords");
    // on a phone: no offer to save the test's password
    tt_do(function() { text_input_focus(tt_new({ password: true, autofill: os_type == os_android ? TextInputAutofill.None : TextInputAutofill.Password })); });
    tt_wait_event(TextInputEvent.Focus);
    tt_do(function() { text_input_simulate_text("Secret1"); });
    tt_wait_text("Secret1");
    tt_do(function()
    {
        var _f = global.tt_state.field;
        text_input_command(_f, TextInputCommand.SelectAll, false);
        tt_same(text_input_command(_f, TextInputCommand.Copy, false), TextInputError.NotAllowed, "a password isn't copied");
        tt_same(text_input_command(_f, TextInputCommand.Cut, false), TextInputError.NotAllowed, "nor cut");
        tt_ok(!text_input_can_undo(_f), "nor remembered for undo");
        tt_ok(string_pos("S", text_input_get_missing(_f)) == 0, "its letters aren't even measured");
        text_input_set_option(_f, TextInputOption.Password, 0);
        tt_same(tt_text(), "Secret1", "shown, it is the same");
    });
    tt_do(function() { text_input_blur(); });
}

function tt_layout()
{
    tt_part("layout");
    tt_do(function()
    {
        var _f = tt_new({ multiline: true });
        text_input_set_size(_f, 200, 72);
        text_input_set_text(_f, "The quick brown fox jumps over the lazy dog\n\n日本語の文章も折り返します。とても長い文です。", false);
        text_input_measure(_f, fnt_ti_demo);
        tt_ok(text_input_get_revision(_f) > 0, "every letter is measured");
        tt_same(text_input_get_missing(_f), "", "none is missing");
        var _lines = text_input_get_line_count(_f);
        tt_ok(_lines >= 5 && _lines <= 9, $"lines: {_lines}");
        tt_same(text_input_get_content_height(_f), _lines * 24, "their height");
        tt_ok(text_input_get_content_width(_f) <= 200, "they fit");
        var _a = text_input_get_rect(_f, 0), _b = text_input_get_rect(_f, 4);
        tt_ok(_a.x == 0 && _b.y == _a.y && abs(_b.x - string_width("The ")) < 1.5, "where a letter is");
        tt_same(text_input_index_at(_f, _b.x + 1, _b.y + 5), 4, "which letter is there");
        tt_same(text_input_get_scroll_y(_f), _lines * 24 - 72, "the caret at the end is in view");
        text_input_scroll_to(_f, 0, 0);
        tt_same(text_input_get_scroll_y(_f), 0, "scrolled up");
        text_input_pointer(_f, TextInputPointer.Press, _b.x + 2, 5, false);
        tt_same(tt_caret(), 4, "a click");
        text_input_pointer(_f, TextInputPointer.Release, _b.x + 2, 5, false);
        text_input_pointer(_f, TextInputPointer.Press, _b.x + 2, 5, false);
        tt_same(text_input_get_selected_text(_f), "quick", "a double click");
        text_input_pointer(_f, TextInputPointer.Release, _b.x + 2, 5, false);
        text_input_pointer(_f, TextInputPointer.Press, _b.x + 2, 5, false);
        tt_same(string_length(text_input_get_selected_text(_f)), 44, "a triple click");
        text_input_pointer(_f, TextInputPointer.Release, _b.x + 2, 5, false);
        text_input_blur();

        var _buffer = buffer_create(4096, buffer_fixed, 1);
        buffer_fill(_buffer, 0, buffer_u8, 0, 4096);
        var _bytes = text_input_get_view(_f, _buffer, 0);
        tt_ok(_bytes > 100 && _bytes <= 4096, $"the view: {_bytes} bytes");
        tt_ok(text_input_get_view(_f, _buffer, 4090) == _bytes, "too small a buffer: what it needs");
        tt_same(text_input_get_view(_f, _buffer, 5000), TextInputError.InvalidArgument, "outside the buffer");
        tt_same(buffer_peek(_buffer, 8, buffer_f32), 24, "a line's height");
        buffer_delete(_buffer);

        // from right to left
        text_input_set_text(_f, "שלום", false);
        text_input_measure(_f, fnt_ti_demo);
        tt_ok(text_input_get_rect(_f, 0).x > text_input_get_rect(_f, 4).x, "Hebrew goes to the left");
        tt_same(text_input_get_rect(_f, 0).x, 200, "from the right side");
        text_input_command(_f, TextInputCommand.Start, false);
        text_input_command(_f, TextInputCommand.Left, false);
        tt_same(tt_caret(), 1, "Left goes on in it");
        tt_same(text_input_get_visual("abc שלום", TextInputDirection.LeftToRight), "abc םולש", "a line ready for draw_text");
        tt_same(text_input_get_visual("plain", TextInputDirection.Auto), "plain", "other text stays as it was");
        // a letter that no font has
        text_input_set_text(_f, chr(0x10fffd), false);
        text_input_measure(_f, fnt_ti_demo);
        var _wide = text_input_get_rect(_f, 1).x;
        tt_ok(_wide > 2, $"a box for an unknown letter: {_wide}, {ord(text_input_get_text(_f))}");
    });
    tt_do(function()
    {
        // speed: a letter in a long text
        var _f = tt_new({ multiline: true });
        text_input_set_size(_f, 400, 300);
        text_input_set_text(_f, string_repeat("The quick brown fox jumps over the lazy dog. ", 400), false);
        text_input_measure(_f, fnt_ti_demo);
        var _from = get_timer();
        repeat (20) { text_input_insert(_f, "a"); text_input_get_revision(_f); }
        array_push(global.tt_state.lines, $"  a letter in a text of 18000: {(get_timer() - _from) / 20000} ms");
    });
}

function tt_boxes()
{
    tt_part("TextInputBox");
    tt_do(function()
    {
        var _t = global.tt_state;
        _t.heard = [];
        _t.box = new TextInputBox(760, 60, 480, 120, { multiline: true, font: fnt_ti_demo, max_length: 200, placeholder: "write" }, function(_event, _box, _detail)
        {
            array_push(global.tt_state.heard, [_event, _box == global.tt_state.box, _detail]);
        });
        _t.box.focus();
        tt_ok(_t.box.is_focused(), "focused");
        tt_ok(_t.box.contains(800, 100) && !_t.box.contains(100, 100), "contains");
    });
    tt_wait_event(TextInputEvent.Focus);
    tt_do(function() { text_input_simulate_text("Boxes: 日本 "); });
    tt_wait("typed into it", function() { return global.tt_state.box.get_text() == "Boxes: 日本 "; });
    tt_do(function() { text_input_simulate_composition("abc", 3, 1, 2, false); });
    tt_wait("composed in it", function() { return global.tt_state.box.get_text() == "Boxes: 日本 abc"; });
    tt_wait("drawn", function() { return global.tt_state.box.__drawn == text_input_get_revision(global.tt_state.box.field) && surface_exists(global.tt_state.box.__surface); });
    tt_do(function()
    {
        var _b = global.tt_state.box, _h = global.tt_state.heard;
        tt_ok(_h[0][1], "its events come with the box");
        tt_ok(_b.__caret[0] > 50, "its caret");
        // is there really something on the picture? Rows of pixels are looked at, one by one
        var _lit = 0;
        var _buffer = buffer_create(surface_get_width(_b.__surface) * surface_get_height(_b.__surface) * 4, buffer_fixed, 1);
        buffer_get_surface(_buffer, _b.__surface, 0);
        for (var _i = 3; _i < buffer_get_size(_buffer); _i += 4) if (buffer_peek(_buffer, _i, buffer_u8) > 100) _lit++;
        buffer_delete(_buffer);
        tt_ok(_lit > 300, $"letters on the picture: {_lit} pixels");
        _b.set_text("new");
        tt_same(_b.get_text(), "new", "set_text");
        _b.blur();
        tt_ok(!_b.is_focused(), "blurred");
    });
}

function tt_end()
{
    tt_part("the end");
    tt_do(function()
    {
        var _t = global.tt_state, _box = _t.box, _number = _box.field;
        _t.box = undefined;
        _box.destroy();
        _box.destroy();
        tt_ok(!text_input_exists(_number), "the box is gone");
        tt_same(text_input_on_keyboard(function(_visible, _height) { global.tt_state.keyboards++; }), TextInputError.Ok, "listen to the keyboard");
        tt_same(text_input_on_keyboard(undefined), TextInputError.Ok, "stop listening");
        text_input_destroy(_t.field);
        text_input_shutdown();
        tt_same(text_input_get_focus(), 0, "everything is gone");
        // the fonts are gone too: Tools must not use the old numbers
        var _f = tt_new({ text: "after" });
        text_input_measure(_f, fnt_ti_demo);
        tt_ok(text_input_get_revision(_f) > 0, "it goes on after a shutdown");
        text_input_destroy(_f);
        _t.field = 0;
    });
}
