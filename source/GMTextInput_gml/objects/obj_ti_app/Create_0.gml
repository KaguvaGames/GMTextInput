/// The demo's controller: shows one page at a time, and runs the autotest
names = ["F1 Chat", "F2 Name", "F3 Sign in", "F4 Notes", "F5 Tests"];
page = -1;
scene = undefined;
draw_set_font(fnt_ti_demo);
display_set_gui_size(DEMO_W, DEMO_H);
if (os_browser == browser_not_a_browser && os_type != os_android && os_type != os_ios) window_set_size(DEMO_W, DEMO_H);
surface_resize(application_surface, DEMO_W, DEMO_H);

open_page = function(_page)
{
    if (scene != undefined) scene.clean();
    scene = undefined;
    page = _page;
    demo_pictures();
    switch (_page)
    {
        case 0: scene = new DemoChat(); break;
        case 1: scene = new DemoName(); break;
        case 2: scene = new DemoSignIn(); break;
        case 3: scene = new DemoNotes(); break;
        case 4: if (!variable_global_exists("tt_state") || global.tt_state.done) tt_start(); break;
    }
};

// Unattended run: GMTEXTINPUT_AUTOTEST=1, the argument -autotest, or ?autotest=1 in a browser. Tests, pictures of the pages, the
// log file, and the game ends
global.ti_autotest = DEMO_AUTOTEST || (os_browser == browser_not_a_browser && environment_get_variable("GMTEXTINPUT_AUTOTEST") != "");
autotest = DEMO_AUTOTEST || (os_browser == browser_not_a_browser && environment_get_variable("GMTEXTINPUT_AUTOTEST") != "");
for (var _i = 0; _i <= parameter_count(); _i++) if (string_pos("autotest", parameter_string(_i)) > 0) autotest = true;
// GMTEXTINPUT_PAGE=0..3 or the argument -page=n: opens that page and writes down the events, for tests with real input methods
var _first = os_browser == browser_not_a_browser ? environment_get_variable("GMTEXTINPUT_PAGE") : "";
watch = _first != "";
for (var _i = 0; _i <= parameter_count(); _i++)
{
    var _p = string_pos("page=", parameter_string(_i));
    if (_p > 0) { _first = string_char_at(parameter_string(_i), _p + 5); watch = true; }
}
watched = "";
order = [4, 0, 1, 2, 3];
turn = -1;
shot = "";
hold = false;
frames = 0;
if (autotest) exception_unhandled_handler(function(_e)
{
    show_debug_message($"TI: exception {_e.longMessage}");
    if (os_browser == browser_not_a_browser)
    {
        var _f = file_text_open_write("gmtextinput_autotest_log.txt");
        if (variable_global_exists("tt_state")) for (var _i = 0; _i < array_length(global.tt_state.lines); _i++) file_text_write_string(_f, global.tt_state.lines[_i] + "\n");
        file_text_write_string(_f, $"{_e.longMessage}\nRESULT=FAIL\n");
        file_text_close(_f);
    }
    return 1;
});
else open_page(_first == "" ? 0 : clamp(real(_first), 0, 3));
