/// @desc Pages and the autotest
if (!text_input_is_ready()) exit; // a browser that loads the WebAssembly part late
if (!autotest)
{
    for (var _i = 0; _i < 5; _i++) if (keyboard_check_pressed(vk_f1 + _i)) open_page(_i);
    if (mouse_check_button_pressed(mb_left) && device_mouse_y_to_gui(0) < 44) open_page(clamp(device_mouse_x_to_gui(0) div (DEMO_W / 5), 0, 4));
    if (scene != undefined) scene.step();
    if (watch && page < 2 && ++frames == 30) scene.box.focus();
    if (page == 4) tt_step();
    if (watch && page < 2)
    {
        // what real input methods do, for the tests with them. Only on the pages without a password
        var _c = text_input_get_composition(scene.box.field), _now = $"text '{scene.box.get_text()}' caret {text_input_get_caret(scene.box.field)}";
        if (_c != undefined) _now += $" composing '{_c.text}' at {_c.start}, caret {_c.caret}, {_c.clauses} clauses";
        if (scene.box.field != text_input_get_focus()) _now += " (no focus)";
        if (_now != watched)
        {
            watched = _now;
            show_debug_message("TI: " + _now);
            if (os_browser == browser_not_a_browser)
            {
                var _f = file_text_open_append("gmtextinput_autotest_watch.txt");
                file_text_write_string(_f, _now + "\n");
                file_text_close(_f);
            }
        }
    }
    exit;
}

frames++;
if (turn < 0 && frames < 30) exit; // let the window appear
var _over = turn < 0 || (page == 4 ? global.tt_state.done && frames > 5 : scene.autoplay(frames));
if (_over)
{
    if (page >= 0)
    {
        if (!hold) { hold = true; shot = ["chat", "name", "signin", "notes", "tests"][page]; exit; } // one more frame for the picture
        hold = false;
    }
    turn++;
    frames = 0;
    if (turn < array_length(order)) open_page(order[turn]);
    else
    {
        var _t = global.tt_state, _text = $"GMTextInput {text_input_get_version()} on os {os_type}, browser {os_browser}\n", _result = _t.failed == 0 ? "PASS" : "FAIL";
        for (var _i = 0; _i < array_length(_t.lines); _i++) _text += _t.lines[_i] + "\n";
        _text += $"{_t.passed} passed, {_t.failed} failed\nRESULT={_result}\n";
        show_debug_message($"TI: autotest] {_result} {_t.passed} passed, {_t.failed} failed RESULT={_result}");
        autotest = false;
        if (os_browser == browser_not_a_browser)
        {
            var _f = file_text_open_write("gmtextinput_autotest_log.txt");
            file_text_write_string(_f, _text);
            file_text_close(_f);
            game_end();
        }
        exit;
    }
}
if (scene != undefined) scene.step();
if (page == 4) tt_step();
