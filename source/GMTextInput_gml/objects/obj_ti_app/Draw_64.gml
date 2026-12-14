draw_set_font(fnt_ti_demo);
if (!text_input_is_ready()) { demo_text(24, 60, "loading..."); exit; }
if (scene != undefined) scene.draw();
for (var _i = 0; _i < 5; _i++)
{
    var _w = DEMO_W / 5, _x = _i * _w;
    draw_set_color(_i == page ? #2f6f8f : #26313d);
    draw_rectangle(_x + 2, 4, _x + _w - 3, 40, false);
    demo_text(_x + 14, 10, names[_i]);
}
if (page == 4)
{
    tt_draw();
    var _t = global.tt_state, _n = array_length(_t.lines), _from = max(0, _n - 24);
    demo_text(24, 56, $"{_t.passed} passed, {_t.failed} failed{_t.done ? "" : ", testing " + _t.part}", _t.failed == 0 ? #81b29a : #e07a5f, 1.4);
    for (var _i = _from; _i < _n; _i++) demo_text(24, 100 + (_i - _from) * 24, _t.lines[_i], #c9d6e2);
}
