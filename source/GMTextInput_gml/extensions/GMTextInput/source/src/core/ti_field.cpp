// Editing: text, caret, selection, composition, undo, filters, focus.
#include "ti_field.h"

#include <algorithm>
#include <chrono>

namespace gmtextinput
{

std::map<int, std::unique_ptr<Field>> g_fields;
std::map<int, Font> g_fonts;

namespace
{

std::recursive_mutex g_lock;
int g_depth = 0, g_focus = 0;
bool g_fromPlatform = false;
struct Waiting
{
    std::function<void(Event, double)> callback;
    Event event;
    double detail;
};
std::vector<Waiting> g_events;
std::vector<std::function<void()>> g_later;
std::unordered_set<int> g_touched;

constexpr std::size_t kUndoLetters = 2000000;

Snapshot snapshotOf(const Field& f)
{
    Snapshot s;
    s.id = f.id;
    s.text = f.text;
    s.anchor = f.anchor;
    s.caret = f.caret;
    s.composing = f.composing;
    s.compStart = f.compStart;
    s.compLength = f.compLength;
    for (int i = 0; i < OptionCount; i++)
        s.option[i] = static_cast<int>(f.option[i]);
    s.place = {f.placeX, f.placeY, f.width * f.scaleX, f.height * f.scaleY};
    s.windowW = f.windowW;
    s.windowH = f.windowH;
    return s;
}

} // namespace

double now()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

Field* findField(int id)
{
    const auto i = g_fields.find(id);
    return i == g_fields.end() ? nullptr : i->second.get();
}
int focusId() { return g_focus; }
bool fromPlatform() { return g_fromPlatform; }

void mark(Field& f, unsigned dirty)
{
    f.dirty |= dirty;
    g_touched.insert(f.id);
    if (dirty & (kText | kOptions))
        f.stale = true;
    if (dirty & (kText | kSelection))
        f.follow = true;
}

void emit(Field& f, Event e, double detail)
{
    if (f.callback)
        g_events.push_back({f.callback, e, detail});
}

void later(std::function<void()> action) { g_later.push_back(std::move(action)); }

bool snapshot(Snapshot& out)
{
    Scope s(-1);
    if (!s)
        return false;
    out = snapshotOf(*s.f);
    return true;
}

Scope::Scope(int id, bool platform)
{
    g_lock.lock();
    if (g_depth++ == 0)
        g_fromPlatform = platform;
    f = findField(id < 0 ? g_focus : id);
}

Scope::~Scope()
{
    if (g_depth > 1)
    {
        g_depth--;
        g_lock.unlock();
        return;
    }
    Snapshot s;
    unsigned dirty = 0;
    bool tell = false;
    for (int id : g_touched)
        if (Field* t = findField(id))
        {
            t->revision = t->revision >= 0x3fffffff ? 1 : t->revision + 1;
            if (id == g_focus)
            {
                dirty = t->dirty;
                tell = (dirty & kForce) || (!g_fromPlatform && (dirty & (kText | kSelection | kComposition | kOptions)));
                if (tell)
                    s = snapshotOf(*t);
            }
            // a change of the text also moves the caret: one event is enough
            if (t->dirty & kText)
                emit(*t, Event::Change, t->size());
            else if (t->dirty & kSelection)
                emit(*t, Event::Selection, t->caret);
            if (t->dirty & kComposition)
                emit(*t, Event::Composition, t->composing ? t->compLength : 0);
            t->dirty = 0;
        }
    g_touched.clear();
    std::vector<Waiting> events;
    std::vector<std::function<void()>> actions;
    events.swap(g_events);
    actions.swap(g_later);
    g_depth--;
    g_lock.unlock();
    for (auto& a : actions)
        a();
    if (tell)
        platform::changed(s, dirty);
    if (dirty)
        platform::moved();
    wipe(s.text);
    for (auto& e : events)
        e.callback(e.event, e.detail);
}

// ---------------------------------------------------------------------------------------------------------------------
// Undo
// ---------------------------------------------------------------------------------------------------------------------
void forget(std::vector<Edit>& edits)
{
    for (Edit& e : edits)
    {
        wipe(e.removed);
        wipe(e.inserted);
    }
    edits.clear();
}

namespace
{

// Adds to the last step when both belong together: letters of one word, one composition
bool joinsLast(Field& f, int pos, const Str& removed, const Str& inserted, int kind, double time)
{
    if (f.undo.empty())
        return false;
    Edit& last = f.undo.back();
    const int lastEnd = last.pos + static_cast<int>(last.inserted.size()), length = static_cast<int>(removed.size());
    if (kind != last.kind)
        return false;
    if (kind == 4)
    {
        if (pos < last.pos || pos + length > lastEnd)
            return false;
        last.inserted.replace(at(pos - last.pos), at(length), inserted);
        return true;
    }
    if (time - last.time > 2)
        return false;
    if (kind == 1)
    {
        if (!removed.empty() || pos != lastEnd || last.inserted.empty() || inserted.size() != 1 || inserted[0] == '\n'
            || (wordClass(last.inserted.back()) == Word::Space && wordClass(inserted[0]) != Word::Space))
            return false;
        last.inserted += inserted;
        return true;
    }
    if (kind == 2 && pos + length == last.pos)
    {
        last.removed.insert(0, removed);
        last.pos = pos;
        return true;
    }
    if (kind == 3 && pos == last.pos)
    {
        last.removed += removed;
        return true;
    }
    return false;
}

void remember(Field& f, int pos, const Str& removed, const Str& inserted, int anchor, int caret, int kind)
{
    forget(f.redo);
    const int limit = f.opt(UndoLimit);
    if (f.on(Password) || limit <= 0)
        return;
    const double t = now();
    if (!joinsLast(f, pos, removed, inserted, kind, t))
    {
        Edit e;
        e.pos = pos;
        e.removed = removed;
        e.inserted = inserted;
        e.anchor0 = anchor;
        e.caret0 = caret;
        e.kind = kind;
        f.undo.push_back(std::move(e));
        std::size_t letters = 0;
        for (const Edit& x : f.undo)
            letters += x.removed.size() + x.inserted.size();
        while (f.undo.size() > static_cast<std::size_t>(limit) || (letters > kUndoLetters && f.undo.size() > 1))
        {
            letters -= f.undo.front().removed.size() + f.undo.front().inserted.size();
            f.undo.erase(f.undo.begin());
        }
    }
    f.undo.back().anchor1 = f.anchor;
    f.undo.back().caret1 = f.caret;
    f.undo.back().time = t;
}

void undoOrRedo(Field& f, bool redo)
{
    std::vector<Edit>& from = redo ? f.redo : f.undo;
    std::vector<Edit>& to = redo ? f.undo : f.redo;
    if (from.empty() || !writable(f))
        return;
    Edit e = std::move(from.back());
    from.pop_back();
    const Str &out = redo ? e.removed : e.inserted, &in = redo ? e.inserted : e.removed;
    const int pos = std::min(e.pos, f.size());
    put(f, pos, std::min(f.size(), pos + static_cast<int>(out.size())), in);
    f.anchor = std::clamp(redo ? e.anchor1 : e.anchor0, 0, f.size());
    f.caret = std::clamp(redo ? e.caret1 : e.caret0, 0, f.size());
    f.after = redo;
    f.goal = -1;
    e.kind = 0;
    to.push_back(std::move(e));
}

} // namespace

// ---------------------------------------------------------------------------------------------------------------------
// Changes of the text
// ---------------------------------------------------------------------------------------------------------------------

// A password's old letters are overwritten in memory
void put(Field& f, int from, int to, const Str& s)
{
    if (f.on(Password))
    {
        Str fresh;
        fresh.reserve(f.text.size() + s.size());
        fresh.append(f.text, 0, at(from)).append(s).append(f.text, at(to), Str::npos);
        wipe(f.text);
        f.text.swap(fresh);
    }
    else
        f.text.replace(at(from), at(to - from), s);
    f.dragging = false; // it counted in the old text
    f.clicks = 0;
    mark(f, kText);
}

// kind: 1 typed, 2 deleted backwards, 3 deleted forwards, 4 composition, 0 anything else
void change(Field& f, int from, int to, const Str& s, int kind)
{
    const Str removed = f.on(Password) ? Str() : f.text.substr(at(from), at(to - from));
    const int anchor = f.anchor, caret = f.caret;
    put(f, from, to, s);
    f.anchor = f.caret = from + static_cast<int>(s.size());
    f.after = !s.empty();
    f.goal = -1;
    remember(f, from, removed, s, anchor, caret, kind);
}

namespace
{

bool allowedLetter(const Field& f, char32_t c)
{
    if (c == '\n')
        return true;
    if (f.blocked.find(c) != Str::npos)
        return false;
    if (!f.allowed.empty() && f.allowed.find(c) != Str::npos)
        return true;
    const bool digit = c >= '0' && c <= '9', latin = c < 128 && (c | 32) >= 'a' && (c | 32) <= 'z';
    const bool letter = static_cast<int>(wordClass(c)) >= static_cast<int>(Word::Letter) && c != '_';
    switch (static_cast<FilterKind>(f.opt(Filter)))
    {
    case FilterKind::Digits: return digit;
    case FilterKind::Integer: return digit || c == '-';
    case FilterKind::Decimal: return digit || c == '-' || c == '.' || c == ',';
    case FilterKind::Letters: return letter && !digit;
    case FilterKind::Alphanumeric: return letter;
    case FilterKind::Ascii: return c >= 32 && c < 127;
    case FilterKind::Identifier: return digit || latin || c == '_' || c == '-' || c == '.';
    default: return f.allowed.empty();
    }
}

} // namespace

// What of s may go in place of [from, to). limits: also the length
Str clean(Field& f, const Str& s, int from, int to, bool limits)
{
    Str out;
    bool filtered = false;
    const bool lines = f.on(Multiline);
    const auto kind = static_cast<FilterKind>(f.opt(Filter));
    const bool number = kind == FilterKind::Integer || kind == FilterKind::Decimal;
    const auto has = [&](char32_t a, char32_t b) {
        for (int i = 0; i < f.size(); i++)
            if ((i < from || i >= to) && (f.text[at(i)] == a || f.text[at(i)] == b))
                return true;
        return out.find(a) != Str::npos || out.find(b) != Str::npos;
    };
    for (std::size_t i = 0; i < s.size(); i++)
    {
        char32_t c = s[i];
        if (c == '\r')
        {
            if (i + 1 < s.size() && s[i + 1] == '\n')
                continue;
            c = '\n';
        }
        if (c == 0x2028 || c == 0x2029 || c == 0x0b || c == 0x0c || c == 0x85)
            c = '\n';
        if ((c == '\n' || c == '\t') && !lines)
            c = ' ';
        if ((c < 32 && c != '\n' && c != '\t') || c == 127 || (c >= 0x80 && c < 0xa0) || c == 0xfffe || c == 0xffff || c == 0xfeff)
            continue; // control characters
        bool ok = allowedLetter(f, c);
        if (ok && number && f.allowed.find(c) == Str::npos)
        {
            if (c == '-')
                ok = from == 0 && out.empty() && !has('-', '-');
            else if (c == '.' || c == ',')
                ok = !has('.', ',');
            else if (c != '\n' && from == 0 && out.empty() && to < f.size() && f.text[at(to)] == '-')
                ok = false; // nothing goes before the sign
        }
        if (ok)
            out += c;
        else
            filtered = true;
    }
    if (filtered)
        emit(f, Event::Refused, static_cast<double>(Refusal::Filtered));
    if (!limits)
        return out;
    const int most = f.opt(MaxLength), bytes = f.opt(MaxBytes);
    int fits = static_cast<int>(out.size());
    if (most > 0)
        fits = std::min(fits, std::max(0, most - (f.size() - (to - from))));
    if (bytes > 0)
    {
        int left = bytes, i = 0;
        for (int k = 0; k < f.size(); k++)
            if (k < from || k >= to)
                left -= utf8Length(f.text[at(k)]);
        while (i < fits && left >= utf8Length(out[at(i)]))
            left -= utf8Length(out[at(i++)]);
        fits = i;
    }
    if (fits < static_cast<int>(out.size()))
    {
        while (fits > 0 && !isGraphemeBreak(out, fits))
            fits--;
        out.resize(at(fits));
        emit(f, Event::Refused, static_cast<double>(Refusal::TooLong));
    }
    return out;
}

bool writable(Field& f)
{
    if (!f.on(ReadOnly))
        return true;
    emit(f, Event::Refused, static_cast<double>(Refusal::ReadOnly));
    return false;
}

void insertClean(Field& f, const Str& s, int from, int to, int kind)
{
    if (!writable(f))
    {
        mark(f, kForce);
        return;
    }
    Str c = clean(f, s, from, to, true);
    if (c != s)
        mark(f, kForce); // an editor of the platform's own has more than we took
    // a refused letter doesn't delete what is selected
    if (!c.empty() || (s.empty() && from != to))
        change(f, from, to, c, kind);
    wipe(c);
}

void clearComposition(Field& f)
{
    f.composing = false;
    f.compStart = f.compLength = 0;
    f.clauses.clear();
    wipe(f.compReplaced);
    if (!f.undo.empty() && f.undo.back().kind == 4)
    {
        if (f.undo.back().inserted == f.undo.back().removed)
            f.undo.pop_back();
        else
            f.undo.back().kind = 5; // closed: nothing joins it
    }
    mark(f, kComposition);
}

// keep: what was composed stays, as far as filters and limits let it. Otherwise what was there before comes back
void stopComposition(Field& f, bool keep)
{
    if (!f.composing)
        return;
    const int from = f.compStart, to = f.compStart + f.compLength;
    if (!keep)
    {
        const int anchor = f.compAnchor, caret = f.compCaret;
        const Str back = f.compReplaced;
        change(f, from, to, back, 4);
        f.anchor = std::clamp(anchor, 0, f.size());
        f.caret = std::clamp(caret, 0, f.size());
    }
    else
    {
        Str s = f.text.substr(at(from), at(to - from)), c = clean(f, s, from, to, true);
        if (c != s)
        {
            change(f, from, to, c, 4);
            mark(f, kForce);
        }
        wipe(s);
        wipe(c);
    }
    clearComposition(f);
}

void moveCaret(Field& f, int to, bool extend, bool after)
{
    to = std::clamp(to, 0, f.size());
    if (f.caret != to || (!extend && f.anchor != to) || f.after != after)
        mark(f, kSelection);
    f.caret = to;
    f.after = after;
    if (!extend)
        f.anchor = to;
}

// ---------------------------------------------------------------------------------------------------------------------
// Words
// ---------------------------------------------------------------------------------------------------------------------
namespace
{

Word classAt(const Field& f, int i)
{
    const char32_t c = f.text[at(i)];
    if (c == '\n')
        return Word::Space;
    Word w = wordClass(c);
    for (int k = i; w == Word::Mark && k > 0;) // an accent belongs to its letter
        w = wordClass(f.text[at(--k)]);
    if ((c == '\'' || c == 0x2019) && i > 0 && i + 1 < f.size() && wordClass(f.text[at(i - 1)]) == Word::Letter && wordClass(f.text[at(i + 1)]) == Word::Letter)
        return Word::Letter; // don't
    return w == Word::Mark ? Word::Letter : w;
}

int wordLeft(const Field& f, int i)
{
    while (i > 0 && classAt(f, i - 1) == Word::Space)
        i--;
    if (i > 0)
    {
        const Word w = classAt(f, i - 1);
        while (i > 0 && classAt(f, i - 1) == w)
            i--;
    }
    while (i > 0 && !isGraphemeBreak(f.text, i))
        i--;
    return i;
}

int wordRight(const Field& f, int i)
{
    const int n = f.size();
    int how = f.opt(WordMoves);
#if defined(__APPLE__)
    if (how == 0)
        how = 2;
#endif
    const auto space = [&] {
        while (i < n && classAt(f, i) == Word::Space)
            i++;
    };
    if (how == 2)
        space();
    if (i < n)
    {
        const Word w = classAt(f, i);
        while (i < n && w != Word::Space && classAt(f, i) == w)
            i++;
    }
    if (how != 2)
        space(); // to the start of the next word, as Windows does; a Mac stops at the end of this one
    while (i < n && !isGraphemeBreak(f.text, i))
        i++;
    return i;
}

} // namespace

int wordStart(const Field& f, int i)
{
    if (f.on(Password) || f.size() == 0)
        return 0;
    if (i >= f.size() || (i > 0 && classAt(f, i) == Word::Space && classAt(f, i - 1) != Word::Space))
        i = std::min(i, f.size()) - 1;
    const Word w = classAt(f, i);
    while (i > 0 && classAt(f, i - 1) == w && (w != Word::Space || f.text[at(i - 1)] != '\n'))
        i--;
    while (i > 0 && !isGraphemeBreak(f.text, i))
        i--;
    return i;
}

int wordEnd(const Field& f, int i)
{
    const int n = f.size();
    if (f.on(Password))
        return n;
    i = wordStart(f, i);
    if (i >= n)
        return n;
    const Word w = classAt(f, i);
    while (i < n && classAt(f, i) == w && (w != Word::Space || f.text[at(i)] != '\n'))
        i++;
    while (i < n && !isGraphemeBreak(f.text, i))
        i++;
    return i;
}

// ---------------------------------------------------------------------------------------------------------------------
// Commands
// ---------------------------------------------------------------------------------------------------------------------
namespace
{

// Latin letters with accents and emoji go as a whole, in other scripts one mark at a time, as people expect there
int backspaceStart(const Field& f, int i)
{
    const int g = prevGrapheme(f.text, i);
    const char32_t first = f.text[at(g)];
    const bool whole = first < 0x590 || (first >= 0x1e00 && first < 0x2000) || first >= 0x1f000 || isPictograph(first) || isPictograph(f.text[at(i - 1)]);
    return i - g <= 1 || whole ? g : i - 1;
}

void deleteRange(Field& f, int from, int to, int kind)
{
    if (from < to && writable(f))
    {
        change(f, from, to, Str(), kind);
        f.after = from > 0;
    }
}

void verticalMove(Field& f, int by, bool extend)
{
    update(f);
    const int line = lineOf(f, f.caret, f.after), last = static_cast<int>(f.lines.size()) - 1;
    if (f.goal < 0)
        f.goal = xInLine(f, line, f.caret, f.after);
    const double goal = f.goal;
    int want = line + by;
    if (by < -1 || by > 1) // a page stops at the first or last line
        want = std::clamp(want, 0, last);
    if (want < 0 || want > last || want == line)
    {
        if (f.on(Multiline))
            moveCaret(f, by < 0 ? 0 : f.size(), extend, by > 0);
        emit(f, by < 0 ? Event::Above : Event::Below);
        return;
    }
    bool after = false;
    const int i = indexInLine(f, want, goal, &after);
    moveCaret(f, i, extend, after);
    f.goal = goal;
}

int nextStop(const Field& f, int step)
{
    std::vector<std::pair<int, int>> stops;
    for (const auto& p : g_fields)
        if (p.second->opt(TabStop) > 0)
            stops.push_back({p.second->opt(TabStop), p.first});
    std::sort(stops.begin(), stops.end());
    const auto n = static_cast<int>(stops.size());
    for (int i = 0; i < n && n > 1; i++)
        if (stops[at(i)].second == f.id)
            return stops[at((i + step + n) % n)].second;
    return 0;
}

} // namespace

void doCommand(Field& f, Cmd cmd, bool extend)
{
    if (f.composing)
    {
        const bool keep = cmd != Cmd::Cancel;
        stopComposition(f, keep);
        later([keep] { platform::cancelComposition(keep); });
        if (!keep)
            return;
    }
    const int n = f.size(), a = f.selStart(), b = f.selEnd();
    const bool some = a != b, secret = f.on(Password);
    if (cmd != Cmd::Up && cmd != Cmd::Down && cmd != Cmd::PageUp && cmd != Cmd::PageDown)
        f.goal = -1;
    const auto selectRange = [&](int from, int to) {
        if (f.anchor != from || f.caret != to)
            mark(f, kSelection);
        f.anchor = from;
        f.caret = to;
        f.after = true;
    };
    switch (cmd)
    {
    case Cmd::Left:
    case Cmd::Right:
    {
        update(f);
        // the arrows follow what one sees: in text written from right to left, the next letter is on the left
        const bool forward = (cmd == Cmd::Right) != rtlAt(f, f.caret);
        if (some && !extend)
            moveCaret(f, forward ? b : a, false, false);
        else
            moveCaret(f, forward ? nextGrapheme(f.text, f.caret) : prevGrapheme(f.text, f.caret), extend, false);
        break;
    }
    case Cmd::WordLeft:
    case Cmd::WordRight:
    {
        update(f);
        const bool forward = (cmd == Cmd::WordRight) != rtlAt(f, f.caret);
        moveCaret(f, secret ? (forward ? n : 0) : forward ? wordRight(f, f.caret) : wordLeft(f, f.caret), extend, false);
        break;
    }
    case Cmd::LineStart:
        update(f);
        moveCaret(f, f.lines[at(lineOf(f, f.caret, f.after))].start, extend, false);
        break;
    case Cmd::LineEnd:
        update(f);
        moveCaret(f, f.lines[at(lineOf(f, f.caret, f.after))].end, extend, true);
        break;
    case Cmd::Up: verticalMove(f, -1, extend); break;
    case Cmd::Down: verticalMove(f, 1, extend); break;
    case Cmd::PageUp:
    case Cmd::PageDown:
    {
        const int page = std::max(2, static_cast<int>(f.height / lineHeight(f)) - 1);
        verticalMove(f, cmd == Cmd::PageUp ? -page : page, extend);
        break;
    }
    case Cmd::Start: moveCaret(f, 0, extend, false); break;
    case Cmd::End: moveCaret(f, n, extend, true); break;
    case Cmd::SelectAll: selectRange(0, n); break;
    case Cmd::SelectWord: selectRange(wordStart(f, f.caret), wordEnd(f, f.caret)); break;
    case Cmd::SelectLine:
    {
        int from = f.caret, to = f.caret;
        while (from > 0 && f.text[at(from - 1)] != '\n')
            from--;
        while (to < n && f.text[at(to)] != '\n')
            to++;
        selectRange(from, to);
        break;
    }
    case Cmd::SelectNone: moveCaret(f, f.caret, false, f.after); break;
    case Cmd::DeleteBack:
        if (some)
            deleteRange(f, a, b, 0);
        else if (f.caret > 0)
            deleteRange(f, backspaceStart(f, f.caret), f.caret, 2);
        break;
    case Cmd::DeleteForward:
        if (some)
            deleteRange(f, a, b, 0);
        else
            deleteRange(f, f.caret, nextGrapheme(f.text, f.caret), 3);
        break;
    case Cmd::DeleteWordBack: deleteRange(f, some ? a : secret ? 0 : wordLeft(f, f.caret), some ? b : f.caret, 0); break;
    case Cmd::DeleteWordForward: deleteRange(f, some ? a : f.caret, some ? b : secret ? n : wordRight(f, f.caret), 0); break;
    case Cmd::DeleteToLineStart:
        update(f);
        deleteRange(f, some ? a : f.lines[at(lineOf(f, f.caret, f.after))].start, some ? b : f.caret, 0);
        break;
    case Cmd::DeleteToLineEnd:
        update(f);
        deleteRange(f, some ? a : f.caret, some ? b : f.lines[at(lineOf(f, f.caret, f.after))].end, 0);
        break;
    case Cmd::DeleteSelection: deleteRange(f, a, b, 0); break;
    case Cmd::Undo: undoOrRedo(f, false); break;
    case Cmd::Redo: undoOrRedo(f, true); break;
    case Cmd::Copy:
    case Cmd::Cut:
        if (!some)
            break;
        if (secret)
        {
            emit(f, Event::Refused, static_cast<double>(Refusal::Secret));
            break;
        }
        if (cmd == Cmd::Cut && !writable(f))
            break;
        {
            const Str s = f.text.substr(at(a), at(b - a));
            later([s] { platform::copy(s); });
        }
        if (cmd == Cmd::Cut)
            deleteRange(f, a, b, 0);
        break;
    case Cmd::Paste:
        if (writable(f))
            later([] { platform::paste(); });
        break;
    case Cmd::NewLine:
        if (f.on(Multiline) && (!f.on(EnterSubmits) || extend))
        {
            insertClean(f, U"\n", a, b, 0);
            f.after = false;
            break;
        }
        [[fallthrough]];
    case Cmd::Submit:
        emit(f, Event::Submit, f.size());
        if (f.on(BlurOnSubmit))
            setFocus(0, false);
        break;
    case Cmd::Tab:
        if (f.on(AcceptTab) && f.on(Multiline))
        {
            if (!extend)
                insertClean(f, U"\t", a, b, 0);
            break;
        }
        doCommand(f, extend ? Cmd::Previous : Cmd::Next, false);
        break;
    case Cmd::Next:
    case Cmd::Previous:
    {
        const int to = nextStop(f, cmd == Cmd::Next ? 1 : -1);
        emit(f, cmd == Cmd::Next ? Event::Next : Event::Previous, to);
        if (to && to != f.id)
            setFocus(to, true);
        break;
    }
    case Cmd::Cancel:
        emit(f, Event::Cancel);
        setFocus(0, false);
        break;
    default: break;
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// Focus
// ---------------------------------------------------------------------------------------------------------------------
void setFocus(int id, bool all)
{
    Field* to = findField(id);
    if (g_focus == (to ? id : 0))
    {
        if (to) // touched again: the player may have closed the keyboard
            later([] { platform::showKeyboard(true); });
        return;
    }
    if (Field* old = findField(g_focus))
    {
        if (old->composing)
        {
            stopComposition(*old, true);
            later([] { platform::cancelComposition(true); });
        }
        old->dragging = false;
        mark(*old, kView);
        emit(*old, Event::Blur);
    }
    g_focus = to ? id : 0;
    if (!to)
    {
        later([] { platform::blur(); });
        return;
    }
    if (all && !to->on(Multiline)) // coming with Tab: typing replaces what is there
    {
        to->anchor = 0;
        to->caret = to->size();
        to->after = true;
    }
    mark(*to, kView);
    to->follow = true;
    emit(*to, Event::Focus);
    later([] {
        Snapshot s;
        if (snapshot(s))
            platform::focus(s);
        wipe(s.text);
    });
}

void destroyNow(int id)
{
    Field* f = findField(id);
    if (!f)
        return;
    f->callback = nullptr;
    if (g_focus == id)
        setFocus(0, false);
    wipe(f->text);
    wipe(f->compReplaced);
    forget(f->undo);
    forget(f->redo);
    g_touched.erase(id);
    g_fields.erase(id);
}

}
