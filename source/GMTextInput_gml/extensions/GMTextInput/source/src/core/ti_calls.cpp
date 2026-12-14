// What GML and the platforms ask of the core. Every call locks; the events go out when it ends.
#include "ti_field.h"

#include <algorithm>

namespace gmtextinput
{

namespace
{

int g_nextField = 1;
std::function<void(bool, double)> g_onKeyboard;
bool g_keyboardVisible = false;
double g_keyboardHeight = 0;

// The game changes something while an input method is at work
void endByGame(Field& f, bool keep)
{
    if (!f.composing)
        return;
    stopComposition(f, keep);
    later([keep] { platform::cancelComposition(keep); });
}

void startComposition(Field& f, int from, int to)
{
    f.compAnchor = f.anchor;
    f.compCaret = f.caret;
    f.compReplaced = f.on(Password) ? Str() : f.text.substr(at(from), at(to - from));
    f.composing = true;
    f.compStart = from;
    f.compLength = to - from;
    if (!f.undo.empty() && f.undo.back().kind == 4)
        f.undo.back().kind = 5;
    mark(f, kComposition);
}

} // namespace

// ---------------------------------------------------------------------------------------------------------------------
// From GML
// ---------------------------------------------------------------------------------------------------------------------
int createField(std::function<void(Event, double)> callback)
{
    Scope s(0);
    auto f = std::make_unique<Field>();
    f->id = g_nextField++;
    f->callback = std::move(callback);
    f->option[Wrap] = 1;
    f->option[TabWidth] = 4;
    f->option[UndoLimit] = 200;
    const int id = f->id;
    g_fields[id] = std::move(f);
    return id;
}

int destroyField(int id)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    s.f = nullptr;
    destroyNow(id);
    return Ok;
}

bool fieldExists(int id)
{
    Scope s(id);
    return id > 0 && s;
}

void destroyAll()
{
    {
        Scope s(0);
        while (!g_fields.empty())
            destroyNow(g_fields.begin()->first);
        g_fonts.clear();
        g_onKeyboard = nullptr;
    }
    platform::shutdown();
}

int setOption(int id, int option, double value)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    if (option < 0 || option >= OptionCount || !(value >= 0 && value <= 1000000000))
        return InvalidArgument;
    Field& f = *s.f;
    if (f.option[option] == value)
        return Ok;
    if (option == Password)
    {
        endByGame(f, true);
        forget(f.undo);
        forget(f.redo);
    }
    f.option[option] = value;
    mark(f, kOptions);
    return Ok;
}

double getOption(int id, int option)
{
    Scope s(id);
    return !s ? static_cast<double>(InvalidField) : option < 0 || option >= OptionCount ? static_cast<double>(InvalidArgument) : s.f->option[option];
}

int setAllowed(int id, const Str& allowed, const Str& blocked)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    s.f->allowed = allowed;
    s.f->blocked = blocked;
    return Ok;
}

int setMask(int id, char32_t mask)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    if (mask < 32)
        return InvalidArgument;
    s.f->mask = mask;
    mark(*s.f, kOptions);
    return Ok;
}

int setText(int id, const Str& text, bool keepUndo)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    Field& f = *s.f;
    endByGame(f, false);
    // the game may write what the player may not: only line ends and control characters are looked at
    Str allowed, blocked;
    allowed.swap(f.allowed);
    blocked.swap(f.blocked);
    const double filter = f.option[Filter];
    f.option[Filter] = 0;
    Str c = clean(f, text, 0, f.size(), false);
    f.allowed.swap(allowed);
    f.blocked.swap(blocked);
    f.option[Filter] = filter;
    if (c != f.text)
    {
        if (keepUndo)
            change(f, 0, f.size(), c, 0);
        else
            put(f, 0, f.size(), c);
    }
    if (!keepUndo)
    {
        forget(f.undo);
        forget(f.redo);
    }
    f.goal = -1;
    moveCaret(f, f.size(), false, true);
    wipe(c);
    return Ok;
}

Str getText(int id, int from, int to)
{
    Scope s(id);
    if (!s)
        return Str();
    const int n = s.f->size();
    from = std::clamp(from, 0, n);
    to = to < 0 ? n : std::clamp(to, from, n);
    return s.f->text.substr(at(from), at(to - from));
}

int insertText(int id, const Str& text)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    Field& f = *s.f;
    endByGame(f, true);
    if (f.on(ReadOnly))
        return NotAllowed;
    insertClean(f, text, f.selStart(), f.selEnd(), 0);
    return Ok;
}

int select(int id, int anchor, int caret)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    Field& f = *s.f;
    endByGame(f, true);
    const auto snap = [&](int i) {
        i = std::clamp(i, 0, f.size());
        while (!isGraphemeBreak(f.text, i))
            i--;
        return i;
    };
    const int was = f.anchor;
    f.anchor = snap(anchor);
    if (was != f.anchor)
        mark(f, kSelection);
    moveCaret(f, snap(caret), true, false);
    f.goal = -1;
    return Ok;
}

int command(int id, int cmd, bool extend)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    if (cmd < 0 || cmd >= static_cast<int>(Cmd::Count))
        return InvalidArgument;
    const Cmd c = static_cast<Cmd>(cmd);
    if (s.f->on(ReadOnly) && (c == Cmd::Undo || c == Cmd::Redo || c == Cmd::Cut || c == Cmd::Paste || c == Cmd::NewLine || (c >= Cmd::DeleteBack && c <= Cmd::DeleteSelection)))
        return NotAllowed;
    if (s.f->on(Password) && (c == Cmd::Copy || c == Cmd::Cut))
        return NotAllowed;
    if (c == Cmd::Paste && focusId() != id)
        return NotFocused; // the clipboard's answer can come later, for the field that has the focus
    doCommand(*s.f, c, extend);
    return Ok;
}

int clearUndo(int id)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    forget(s.f->undo);
    forget(s.f->redo);
    return Ok;
}

double query(int id, int what)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    Field& f = *s.f;
    if (what >= QScrollX || what == QRevision)
        update(f);
    switch (what)
    {
    case QLength: return f.size();
    case QCaret: return f.caret;
    case QAnchor: return f.anchor;
    case QRevision: return f.missing.empty() ? static_cast<double>(f.revision) : -static_cast<double>(f.revision);
    case QCanUndo: return f.undo.empty() ? 0 : 1;
    case QCanRedo: return f.redo.empty() ? 0 : 1;
    case QComposing: return f.composing ? 1 : 0;
    case QCompStart: return f.compStart;
    case QCompLength: return f.compLength;
    case QCompCaret: return f.composing ? std::clamp(f.caret - f.compStart, 0, f.compLength) : 0;
    case QScrollX: return f.scrollX;
    case QScrollY: return f.scrollY;
    case QContentW: return f.contentW;
    case QContentH: return static_cast<double>(f.lines.size()) * lineHeight(f);
    case QLines: return static_cast<double>(f.lines.size());
    case QLineHeight: return lineHeight(f);
    case QDirection: return rtlAt(f, f.caret) ? 2 : 1;
    case QBytes:
    {
        double n = 0;
        for (char32_t c : f.text)
            n += utf8Length(c);
        return n;
    }
    default: return InvalidArgument;
    }
}

std::vector<Clause> getClauses(int id)
{
    Scope s(id);
    return s ? s.f->clauses : std::vector<Clause>();
}

int focusField(int id)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    setFocus(id, false);
    return Ok;
}

int blurField()
{
    Scope s(0);
    if (!focusId())
        return NotFocused;
    setFocus(0, false);
    return Ok;
}

int focusedField()
{
    Scope s(0);
    return focusId();
}

int finishComposition(int id, bool keep)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    endByGame(*s.f, keep);
    return Ok;
}

// ---------------------------------------------------------------------------------------------------------------------
// From the platforms
// ---------------------------------------------------------------------------------------------------------------------
bool hasFocus()
{
    Scope s(-1);
    return static_cast<bool>(s);
}

void typedOver(const Str& text, int from, int to)
{
    Scope s(-1, true);
    if (!s)
        return;
    Field& f = *s.f;
    if (f.composing) // the composition becomes this text: one step for undo
    {
        const int a = f.compStart, b = f.compStart + f.compLength;
        Str c = clean(f, text, a, b, true);
        change(f, a, b, c, 4);
        if (c != text)
            mark(f, kForce);
        wipe(c);
        clearComposition(f);
        return;
    }
    if (from < 0)
    {
        from = f.selStart();
        to = f.selEnd();
    }
    from = std::clamp(from, 0, f.size());
    to = std::clamp(to, from, f.size());
    insertClean(f, text, from, to, from == to && text.size() == 1 ? 1 : 0);
}

void typed(const Str& text) { typedOver(text, -1, -1); }

void composeOver(const Str& text, int caret, int from, int to)
{
    Scope s(-1, true);
    if (!s)
        return;
    Field& f = *s.f;
    if (!f.composing)
    {
        if (text.empty())
            return;
        if (!writable(f))
        {
            later([] { platform::cancelComposition(false); });
            return;
        }
        if (from < 0)
        {
            from = f.selStart();
            to = f.selEnd();
        }
        from = std::clamp(from, 0, f.size());
        startComposition(f, from, std::clamp(to, from, f.size()));
    }
    const int start = f.compStart;
    Str one = text;
    if (!f.on(Multiline))
        std::replace(one.begin(), one.end(), U'\n', U' ');
    change(f, start, start + f.compLength, one, 4);
    f.compLength = static_cast<int>(one.size());
    f.clauses.clear();
    f.anchor = f.caret = start + std::clamp(caret, 0, f.compLength);
    f.after = f.caret > start;
    mark(f, kComposition);
    if (one.empty())
        clearComposition(f);
    wipe(one);
}

void compose(const Str& text, int caret, const std::vector<Clause>& clauses)
{
    Scope s(-1, true);
    if (!s)
        return;
    composeOver(text, caret, -1, -1);
    if (s.f->composing)
        s.f->clauses = clauses;
}

void composeEnd(bool keep)
{
    Scope s(-1, true);
    if (s)
        stopComposition(*s.f, keep);
}

void setComposingRange(int from, int to)
{
    Scope s(-1, true);
    if (!s || s.f->on(ReadOnly))
        return;
    Field& f = *s.f;
    stopComposition(f, true);
    from = std::clamp(from, 0, f.size());
    to = std::clamp(to, from, f.size());
    if (from < to)
        startComposition(f, from, to);
}

void hardCommand(Cmd cmd, bool extend)
{
    // keys move things in the core: an editor of the platform's own must hear of it, so this isn't "from the platform"
    Scope s(-1);
    if (s)
        doCommand(*s.f, cmd, extend);
}

void hardSelect(int anchor, int caret)
{
    Scope s(-1, true);
    if (!s)
        return;
    Field& f = *s.f;
    anchor = std::clamp(anchor, 0, f.size());
    caret = std::clamp(caret, 0, f.size());
    if (f.anchor == anchor && f.caret == caret)
        return;
    f.anchor = anchor;
    f.caret = caret;
    f.after = false;
    f.goal = -1;
    mark(f, kSelection);
}

void mirror(const Str& text, int anchor, int caret, int compStart, int compEnd, bool strict)
{
    Scope s(-1, true);
    if (!s)
        return;
    Field& f = *s.f;
    const bool composing = compEnd > compStart, was = f.composing;
    const int wasStart = f.compStart;
    if (composing && !was)
    {
        f.compAnchor = f.anchor;
        f.compCaret = f.caret;
        if (!f.undo.empty() && f.undo.back().kind == 4)
            f.undo.back().kind = 5;
    }
    if (text != f.text)
    {
        if (!writable(f))
        {
            mark(f, kForce);
            return;
        }
        const int n = f.size(), m = static_cast<int>(text.size());
        int a = 0, z = 0;
        while (a < n && a < m && f.text[at(a)] == text[at(a)])
            a++;
        while (z < n - a && z < m - a && f.text[at(n - 1 - z)] == text[at(m - 1 - z)])
            z++;
        Str in = text.substr(at(a), at(m - z - a));
        const bool enter = !f.on(Multiline) && in == U"\n"; // some keyboards send the return key as a line end
        const int kind = composing || was ? 4 : in.size() == 1 && n - z == a ? 1 : in.empty() && n - z - a == 1 ? 2 : 0;
        Str c = enter ? Str() : composing && !strict ? in : clean(f, in, a, n - z, true);
        const bool same = c == in;
        change(f, a, n - z, c, kind);
        wipe(c);
        wipe(in);
        if (!same)
        {
            mark(f, kForce); // it gets our text back
            if (was)
                clearComposition(f);
            if (enter)
                doCommand(f, Cmd::Submit, false);
            return;
        }
    }
    anchor = std::clamp(anchor, 0, f.size());
    caret = std::clamp(caret, 0, f.size());
    if (f.anchor != anchor || f.caret != caret)
    {
        f.anchor = anchor;
        f.caret = caret;
        f.goal = -1;
        f.after = caret > 0;
        mark(f, kSelection);
    }
    if (composing)
    {
        compStart = std::clamp(compStart, 0, f.size());
        compEnd = std::clamp(compEnd, compStart, f.size());
        if (!was || f.compStart != compStart || f.compLength != compEnd - compStart)
            mark(f, kComposition);
        f.composing = true;
        f.compStart = compStart;
        f.compLength = compEnd - compStart;
        f.clauses.assign(1, {0, f.compLength, ClauseStyle::Typed}); // it doesn't tell them
    }
    else if (was)
    {
        // it ended: now the filter and the limit hold for it too
        const int from = std::min(wasStart, f.caret), to = f.caret;
        Str got = f.text.substr(at(from), at(to - from)), c = clean(f, got, from, to, true);
        if (c != got)
        {
            change(f, from, to, c, 4);
            mark(f, kForce);
        }
        wipe(got);
        wipe(c);
        clearComposition(f);
    }
}

void focusLost()
{
    Scope s(-1, true);
    if (s)
        setFocus(0, false);
}

int fieldAtWindow(double x, double y)
{
    Scope s(0);
    for (const auto& p : g_fields)
    {
        const Field& f = *p.second;
        if (now() - f.placedTime < 1 && x >= f.placeX && y >= f.placeY && x < f.placeX + f.width * f.scaleX && y < f.placeY + f.height * f.scaleY)
            return f.id;
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------------------------------
// The keyboard on the screen
// ---------------------------------------------------------------------------------------------------------------------
void onKeyboard(std::function<void(bool, double)> callback)
{
    Scope s(0);
    g_onKeyboard = std::move(callback);
}

void keyboardState(bool& visible, double& height)
{
    Scope s(0);
    visible = g_keyboardVisible;
    height = g_keyboardHeight;
}

void keyboardChanged(bool visible, double height)
{
    std::function<void(bool, double)> call;
    {
        Scope s(0, true);
        if (visible == g_keyboardVisible && height == g_keyboardHeight)
            return;
        g_keyboardVisible = visible;
        g_keyboardHeight = height;
        call = g_onKeyboard;
    }
    if (call)
        call(visible, height);
}

}
