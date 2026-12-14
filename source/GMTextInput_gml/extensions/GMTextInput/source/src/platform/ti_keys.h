// Which command a key stands for. Keys have the numbers of Windows' virtual keys, as GameMaker's vk_ constants.
#pragma once
#include "ti_core.h"

namespace gmtextinput
{

enum Modifier { kShift = 1, kCtrl = 2, kAlt = 4, kCmd = 8 };
enum Key
{
    KeyBack = 8, KeyTab = 9, KeyEnter = 13, KeyEscape = 27, KeyPageUp = 33, KeyPageDown = 34, KeyEnd = 35, KeyHome = 36, KeyLeft = 37, KeyUp = 38,
    KeyRight = 39, KeyDown = 40, KeyInsert = 45, KeyDelete = 46
};

// apple: the habits of a Mac. False when the key isn't for the field
inline bool commandFor(int key, int modifiers, bool apple, Cmd& cmd, bool& extend)
{
    const bool shift = modifiers & kShift, ctrl = modifiers & kCtrl, alt = modifiers & kAlt, super = modifiers & kCmd;
    const bool main = apple ? super : ctrl, word = apple ? alt : ctrl;
    extend = shift;
    const auto is = [&](Cmd c) {
        cmd = c;
        return true;
    };
    if (!apple && (alt || super)) // Alt and Ctrl together are AltGr: that types letters
        return false;
    switch (key)
    {
    case KeyLeft: return is(apple && super ? Cmd::LineStart : word ? Cmd::WordLeft : Cmd::Left);
    case KeyRight: return is(apple && super ? Cmd::LineEnd : word ? Cmd::WordRight : Cmd::Right);
    case KeyUp: return is(apple && super ? Cmd::Start : Cmd::Up);
    case KeyDown: return is(apple && super ? Cmd::End : Cmd::Down);
    case KeyHome: return is(main || apple ? Cmd::Start : Cmd::LineStart);
    case KeyEnd: return is(main || apple ? Cmd::End : Cmd::LineEnd);
    case KeyPageUp: return is(Cmd::PageUp);
    case KeyPageDown: return is(Cmd::PageDown);
    case KeyBack:
        extend = false;
        return is(apple && super ? Cmd::DeleteToLineStart : word ? Cmd::DeleteWordBack : Cmd::DeleteBack);
    case KeyDelete:
        extend = false;
        return is(!apple && shift ? Cmd::Cut : word ? Cmd::DeleteWordForward : Cmd::DeleteForward);
    case KeyInsert:
        extend = false;
        return ctrl ? is(Cmd::Copy) : shift ? is(Cmd::Paste) : false;
    case KeyEnter: return is(Cmd::NewLine);
    case KeyTab: return ctrl || alt || super ? false : is(Cmd::Tab);
    case KeyEscape: return is(Cmd::Cancel);
    default: break;
    }
    if (!main || (apple && ctrl))
        return false;
    extend = false;
    switch (key)
    {
    case 'A': return is(Cmd::SelectAll);
    case 'C': return is(Cmd::Copy);
    case 'X': return is(Cmd::Cut);
    case 'V': return is(Cmd::Paste);
    case 'Z': return is(shift ? Cmd::Redo : Cmd::Undo);
    case 'Y': return is(Cmd::Redo);
    default: return false;
    }
}

}
