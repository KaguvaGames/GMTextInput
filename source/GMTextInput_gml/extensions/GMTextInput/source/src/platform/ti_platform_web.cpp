// Browsers: an invisible <input> or <textarea> at the caret has the keyboard, because only those get input methods, the phone's keyboard,
// autofill and the clipboard's events. It holds the same text as the field. The JavaScript half is in tools/web/bridge.js.
#if defined(__EMSCRIPTEN__)
#include "ti_keys.h"

#include <cstdlib>
#include <cstring>

using namespace gmtextinput;

#define FROM_JS(name) __attribute__((import_module("env"), import_name(#name)))
#define TO_JS(name) __attribute__((export_name(#name), used))

extern "C"
{
// Places in texts are UTF-16 units, as JavaScript counts. what: 1 the text, 2 the options, 4 take the focus
FROM_JS(gmti_js_update) void gmti_js_update(int what, const char* text, int anchor, int caret, const int* options);
FROM_JS(gmti_js_place) void gmti_js_place(double x, double y, double h, double windowW, double windowH);
FROM_JS(gmti_js_blur) void gmti_js_blur();
FROM_JS(gmti_js_copy) int gmti_js_copy(const char* text);
FROM_JS(gmti_js_paste) int gmti_js_paste();
FROM_JS(gmti_js_keyboard) int gmti_js_keyboard(int show);
FROM_JS(gmti_js_touch) int gmti_js_touch();
FROM_JS(gmti_js_text) int gmti_js_text(const char* text);
FROM_JS(gmti_js_compose) int gmti_js_compose(const char* text, int caret, int commit);
}

namespace
{

std::string g_text; // the memory that JavaScript reads from

const char* shared(const Str& s)
{
    for (char& c : g_text)
        c = 0;
    g_text = toUtf8(s);
    return g_text.c_str();
}

void push(const Snapshot& s, int what)
{
    gmti_js_update(what, shared(s.text), toUtf16Index(s.text, s.anchor), toUtf16Index(s.text, s.caret), s.option);
    shared({});
}

} // namespace

extern "C"
{

// The element changed: by a key, an input method, the phone's keyboard, autofill. compEnd = compStart: nothing is composed
TO_JS(gmti_web_mirror) void gmti_web_mirror(char* text, int bytes, int anchor, int caret, int compStart, int compEnd)
{
    Str s = fromUtf8(text, static_cast<std::size_t>(bytes));
    std::memset(text, 0, static_cast<std::size_t>(bytes));
    const auto at = [&](int i) { return fromUtf16Index(s, i); };
    mirror(s, at(anchor), at(caret), at(compStart), at(compEnd), false);
    wipe(s);
}

TO_JS(gmti_web_typed) void gmti_web_typed(char* text, int bytes)
{
    Str s = fromUtf8(text, static_cast<std::size_t>(bytes));
    std::memset(text, 0, static_cast<std::size_t>(bytes));
    typed(s);
    wipe(s);
}

// 0: not for the field, 1: done, 2: the browser's own copy, 3: cut, 4: paste follows
TO_JS(gmti_web_key) int gmti_web_key(int key, int modifiers, int apple, int real)
{
    Cmd cmd = Cmd::Left;
    bool extend = false;
    if (!hasFocus() || !commandFor(key, modifiers, apple != 0, cmd, extend))
        return 0;
    if (real && (cmd == Cmd::Copy || cmd == Cmd::Cut || cmd == Cmd::Paste)) // those events may use the clipboard without asking the player
        return cmd == Cmd::Copy ? 2 : cmd == Cmd::Cut ? 3 : 4;
    hardCommand(cmd, extend);
    return 1;
}

TO_JS(gmti_web_command) void gmti_web_command(int cmd) { hardCommand(static_cast<Cmd>(cmd), false); }

// What the browser's copy event takes along. Null for a password, and without a selection
TO_JS(gmti_web_selected) const char* gmti_web_selected()
{
    Snapshot s;
    if (!snapshot(s) || s.option[Password] || s.anchor == s.caret)
    {
        wipe(s.text);
        return nullptr;
    }
    const int from = std::min(s.anchor, s.caret), to = std::max(s.anchor, s.caret);
    return shared(s.text.substr(static_cast<std::size_t>(from), static_cast<std::size_t>(to - from)));
}

TO_JS(gmti_web_keyboard) void gmti_web_keyboard(int visible, double height) { keyboardChanged(visible != 0, height); }
TO_JS(gmti_web_lost) void gmti_web_lost() { focusLost(); }

// A finger came up: phones show their keyboard only when the focus changes now, so it can't wait for the game. 1: a field has it
TO_JS(gmti_web_touch) int gmti_web_touch(double x, double y)
{
    const int id = fieldAtWindow(x, y);
    if (!id)
        return 0;
    if (id == focusedField())
        gmti_js_keyboard(1);
    else
        focusField(id);
    return 1;
}

}

namespace gmtextinput::platform
{

int focus(const Snapshot& s)
{
    push(s, 7);
    moved();
    return Ok;
}

void blur() { gmti_js_blur(); }

void changed(const Snapshot& s, unsigned dirty)
{
    const int what = (dirty & (kText | kSelection | kComposition | kForce) ? 1 : 0) | (dirty & kOptions ? 2 : 0);
    if (what)
        push(s, what);
}

void moved()
{
    Snapshot s;
    if (!snapshot(s))
        return;
    wipe(s.text);
    const int at = s.composing ? s.compStart : s.caret;
    const Rect r = windowRect(at, at);
    gmti_js_place(r.x, r.y, r.h, s.windowW, s.windowH);
}

void cancelComposition(bool)
{
    Snapshot s;
    if (snapshot(s))
        push(s, 1);
    wipe(s.text);
}

int copy(const Str& text)
{
    const int r = gmti_js_copy(shared(text));
    return r ? Ok : Failed;
}

int paste() { return gmti_js_paste() ? Ok : NotSupported; }
int showKeyboard(bool show) { return gmti_js_keyboard(show) ? Ok : NotSupported; }
int emojiPicker() { return NotSupported; }

void info(Info& out)
{
    out.backend = "browser";
    out.composes = out.blocksKeys = out.autofill = true;
    out.virtualKeyboard = gmti_js_touch() != 0;
}

int simulateText(const Str& text) { return gmti_js_text(shared(text)) ? Ok : Failed; }

int simulateCompose(const Str& text, int caret, const std::vector<Clause>&, bool commit) // browsers tell no clauses
{
    return gmti_js_compose(shared(text), toUtf16Index(text, caret), commit) ? Ok : Failed;
}

int simulateKey(int key, int modifiers) { return gmti_web_key(key, modifiers, 0, 0) ? Ok : InvalidArgument; }

void shutdown() { blur(); }

}
#endif
