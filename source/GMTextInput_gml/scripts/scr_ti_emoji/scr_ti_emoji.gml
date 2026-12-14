// Made by tools/make_emoji.py: the demo's emoji, in the order in which spr_ti_emoji shows them
function demo_emoji()
{
    static _all = "😀😁😂😃😄😅😆😉😊😋😎😍😘🙂🤔😐😏😴😮😢😭😡😱👍👎👋👏🙏💪👀💔🔥🎉🎮🎲🏆🐱🐶🐧🍕🍎🚀🌙🌍💡🎵👨👩👧👦🤣🥰🤩😜🙄🤯🥳💯💀👻🤖🎁🌈🍀";
    return _all;
}

/// Draws one of them
function demo_draw_emoji(_index, _x, _y, _size)
{
    draw_sprite_part_ext(spr_ti_emoji, 0, (_index mod 8) * 48, (_index div 8) * 48, 48, 48, _x, _y, _size / 48, _size / 48, c_white, draw_get_alpha());
}
