// Tests of the editing core without GameMaker: tests/run.sh builds it with the address and undefined-behaviour sanitizers.
// Arguments: the folder with Unicode's GraphemeBreakTest.txt and BidiCharacterTest.txt (optional).
#include "../source/GMTextInput_gml/extensions/GMTextInput/source/src/core/ti_core.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <random>
#include <sstream>

using namespace gmtextinput;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& what)
{
    ok ? g_pass++ : g_fail++;
    if (!ok)
        std::printf("FAIL %s\n", what.c_str());
}
#define SAME(a, b, what) same((a), (b), what, __LINE__)
template <typename A, typename B> static void same(A a, B b, const std::string& what, int line)
{
    std::ostringstream o;
    if (!(a == static_cast<A>(b)))
        o << "line " << line << ": " << what << ": " << a << " instead of " << b;
    check(a == static_cast<A>(b), o.str());
}

static Str g_clipboard;
static int g_focused = 0, g_changed = 0, g_cancelled = 0, g_blurs = 0;
static Snapshot g_last;
namespace gmtextinput::platform
{
int focus(const Snapshot& s)
{
    g_focused = s.id;
    g_last = s;
    return Ok;
}
void blur()
{
    g_focused = 0;
    g_blurs++;
}
void changed(const Snapshot& s, unsigned)
{
    g_changed++;
    g_last = s;
}
void moved() {}
void cancelComposition(bool) { g_cancelled++; }
int copy(const Str& s)
{
    g_clipboard = s;
    return Ok;
}
int paste()
{
    typed(g_clipboard);
    return Ok;
}
int showKeyboard(bool) { return NotSupported; }
int emojiPicker() { return NotSupported; }
void info(Info& i) { i.backend = "test"; }
int simulateText(const Str&) { return Ok; }
int simulateCompose(const Str&, int, const std::vector<Clause>&, bool) { return Ok; }
int simulateKey(int, int) { return Ok; }
void shutdown() {}
}

static std::string g_log;
static int make()
{
    return createField([](Event e, double d) {
        static const char* names[] = {"focus", "blur", "change", "selection", "composition", "submit", "cancel", "next", "previous", "above", "below", "refused", "keyboard"};
        g_log += std::string(names[static_cast<int>(e)]) + " " + std::to_string(static_cast<int>(d)) + ";";
    });
}
static std::string text(int id) { return toUtf8(getText(id)); }
static int caret(int id) { return static_cast<int>(query(id, QCaret)); }
static int anchor(int id) { return static_cast<int>(query(id, QAnchor)); }
static void cmd(int id, Cmd c, bool extend = false) { command(id, static_cast<int>(c), extend); }
static Str u(const char* s) { return fromUtf8(s, std::strlen(s)); }

// 10 wide letters, wide ones 20, spaces 5
static int g_font = 0;
static void measureAll(int id)
{
    for (int guard = 0; guard < 5 && query(id, QRevision) < 0; guard++)
    {
        const Str m = fromUtf8(missingGlyphs(id));
        std::vector<float> r;
        for (std::size_t i = 0; i + 1 < m.size(); i += 2)
        {
            r.push_back(static_cast<float>(m[i]));
            r.push_back(m[i + 1] == 1 ? 0 : static_cast<float>(m[i + 1]));
            r.push_back(m[i + 1] != 1 ? 0.f : m[i] == ' ' ? 5.f : wordClass(m[i]) == Word::Mark ? 0.f : isWide(m[i]) ? 20.f : 10.f);
        }
        setGlyphs(g_font, r.data(), static_cast<int>(r.size() / 3));
    }
    check(query(id, QRevision) > 0, "every letter is measured");
}

static std::vector<char32_t> codes(const std::string& s)
{
    std::istringstream i(s);
    std::vector<char32_t> out;
    std::string w;
    while (i >> w)
        out.push_back(static_cast<char32_t>(std::stoul(w, nullptr, 16)));
    return out;
}

static void unicodeTests(const std::string& folder)
{
    std::ifstream g(folder + "/GraphemeBreakTest.txt");
    std::string line;
    int cases = 0, bad = 0;
    while (std::getline(g, line))
    {
        if (line.empty() || line[0] == '#')
            continue;
        std::istringstream in(line.substr(0, line.find('#')));
        Str s;
        std::vector<int> breaks;
        std::string w;
        while (in >> w)
        {
            if (w == "\xc3\xb7")
                breaks.push_back(static_cast<int>(s.size()));
            else if (w != "\xc3\x97")
                s += static_cast<char32_t>(std::stoul(w, nullptr, 16));
        }
        std::vector<int> got;
        for (int i = 0; i <= static_cast<int>(s.size()); i++)
            if (isGraphemeBreak(s, i))
                got.push_back(i);
        cases++;
        if (got != breaks && bad++ < 5)
            std::printf("grapheme: %s\n", line.c_str());
    }
    std::printf("grapheme clusters: %d cases, %d wrong\n", cases, bad);
    check(cases > 500 && bad == 0, "GraphemeBreakTest.txt");

    std::ifstream b(folder + "/BidiCharacterTest.txt");
    cases = bad = 0;
    while (std::getline(b, line))
    {
        if (line.empty() || line[0] == '#')
            continue;
        std::vector<std::string> part;
        std::istringstream in(line);
        std::string w;
        while (std::getline(in, w, ';'))
            part.push_back(w);
        const auto c = codes(part[0]);
        bool separators = false;
        for (char32_t x : c)
            separators |= x == 0x2029 || x == '\n' || x == '\r' || x == 0x85 || (x >= 0x1c && x <= 0x1e);
        if (separators)
            continue; // the core cuts paragraphs itself
        const int direction = part[1] == "0" ? 1 : part[1] == "1" ? 2 : 0;
        std::vector<unsigned char> levels;
        int base = 0;
        bidiLevels(c.data(), static_cast<int>(c.size()), direction, levels, base);
        bool ok = base == std::stoi(part[2]);
        std::istringstream want(part[3]);
        for (std::size_t i = 0; want >> w; i++)
            if (w != "x" && i < levels.size() && static_cast<int>(levels[i]) != std::stoi(w))
                ok = false;
        cases++;
        if (!ok && bad++ < 5)
        {
            std::printf("bidi: %s | %d:", line.c_str(), base);
            for (unsigned char l : levels)
                std::printf(" %d", l);
            std::printf("\n");
        }
    }
    std::printf("writing directions: %d cases, %d wrong\n", cases, bad);
    check(cases > 50000 && bad == 0, "BidiCharacterTest.txt");
}

struct View
{
    float cx, cy, ch, sx, sy, cw, chh;
    u32 flags;
    struct M
    {
        float x, y, w;
        u32 style;
    };
    struct C
    {
        float x, y;
        u32 selected;
        std::string text;
    };
    std::vector<M> marks, lines;
    std::vector<C> chunks;
};
static View view(int id)
{
    std::vector<unsigned char> b(writeView(id, nullptr, 0));
    const std::size_t n = writeView(id, b.data(), b.size());
    check(n == b.size() && n > 0, "the view's size");
    View v;
    std::size_t p = 0;
    const auto f = [&] { float x; std::memcpy(&x, &b[p], 4); p += 4; return x; };
    const auto i = [&] { u32 x; std::memcpy(&x, &b[p], 4); p += 4; return x; };
    v.cx = f(), v.cy = f(), v.ch = f(), v.sx = f(), v.sy = f(), v.cw = f(), v.chh = f();
    v.flags = i();
    const u32 m = i(), l = i(), c = i();
    for (u32 k = 0; k < m; k++)
    {
        View::M x{};
        x.x = f(), x.y = f(), x.w = f();
        v.marks.push_back(x);
    }
    for (u32 k = 0; k < l; k++)
    {
        View::M x{};
        x.x = f(), x.y = f(), x.w = f(), x.style = i();
        v.lines.push_back(x);
    }
    for (u32 k = 0; k < c; k++)
    {
        View::C x;
        x.x = f(), x.y = f(), x.selected = i();
        x.text = reinterpret_cast<const char*>(&b[p]);
        p += x.text.size() + 1;
        v.chunks.push_back(x);
    }
    check(p == b.size(), "the view is read to its end");
    return v;
}

static void editing()
{
    const int a = make();
    setFieldFont(a, g_font);
    setSize(a, 200, 24);
    focusField(a);
    SAME(g_focused, a, "focus");
    typed(u("Hello"));
    typed(u(" "));
    typed(u("world"));
    SAME(text(a), std::string("Hello world"), "typing");
    SAME(caret(a), 11, "caret");
    cmd(a, Cmd::WordLeft);
    SAME(caret(a), 6, "word left");
    cmd(a, Cmd::WordLeft, true);
    SAME(caret(a), 0, "word left again");
    SAME(anchor(a), 6, "selection");
    cmd(a, Cmd::Copy);
    SAME(toUtf8(g_clipboard), std::string("Hello "), "copy");
    cmd(a, Cmd::Cut);
    SAME(text(a), std::string("world"), "cut");
    cmd(a, Cmd::End);
    cmd(a, Cmd::Paste);
    SAME(text(a), std::string("worldHello "), "paste");
    cmd(a, Cmd::Undo);
    SAME(text(a), std::string("world"), "undo the paste");
    cmd(a, Cmd::Undo);
    SAME(text(a), std::string("Hello world"), "undo the cut");
    SAME(anchor(a), 6, "undo brings the selection back");
    cmd(a, Cmd::Redo);
    SAME(text(a), std::string("world"), "redo");
    setText(a, Str(), false);
    for (char c : std::string("one two"))
        typed(Str(1, static_cast<char32_t>(c)));
    cmd(a, Cmd::Undo);
    SAME(text(a), std::string("one "), "undo takes the last word");
    cmd(a, Cmd::Undo);
    SAME(text(a), std::string(""), "undo takes the first word");
    SAME(query(a, QCanUndo), 0, "nothing left to undo");

    // families, flags and accents go as one
    setText(a, u("a\xf0\x9f\x91\xa8\xe2\x80\x8d\xf0\x9f\x91\xa9\xe2\x80\x8d\xf0\x9f\x91\xa7" "e\xcc\x81"), false);
    SAME(query(a, QLength), 8, "code points");
    cmd(a, Cmd::DeleteBack);
    SAME(query(a, QLength), 6, "an accent goes with its letter");
    cmd(a, Cmd::Left);
    SAME(caret(a), 1, "over a family");
    select(a, 3, 3);
    SAME(caret(a), 1, "never inside a family");

    // filters and limits
    setText(a, Str(), false);
    setOption(a, Filter, static_cast<int>(FilterKind::Integer));
    g_log.clear();
    typed(u("12a"));
    SAME(text(a), std::string("12"), "only digits");
    check(g_log.find("refused 2;") != std::string::npos, "refused: filtered");
    cmd(a, Cmd::Start);
    typed(u("-"));
    typed(u("-"));
    cmd(a, Cmd::Start);
    typed(u("3"));
    SAME(text(a), std::string("-12"), "one sign, in front");
    setOption(a, Filter, 0);
    setOption(a, MaxLength, 5);
    setText(a, Str(), false);
    typed(u("abcdefgh"));
    SAME(text(a), std::string("abcde"), "the longest");
    setOption(a, MaxLength, 0);
    setOption(a, MaxBytes, 7);
    setText(a, Str(), false);
    typed(u("\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e"));
    SAME(query(a, QLength), 2, "two letters of three bytes fit in seven");
    setOption(a, MaxBytes, 0);
    setAllowed(a, u("xyz"), Str());
    setText(a, Str(), false);
    typed(u("axbycz"));
    SAME(text(a), std::string("xyz"), "only the allowed ones");
    setAllowed(a, Str(), u("q"));
    typed(u("qq!"));
    SAME(text(a), std::string("xyz!"), "not the blocked ones");
    setAllowed(a, Str(), Str());
    typed(u("a\r\nb\tc\x01"));
    SAME(text(a), std::string("xyz!a b c"), "line ends in one line");

    // composition
    setText(a, u("ab"), false);
    select(a, 1, 1);
    g_log.clear();
    compose(u("\xe3\x81\xab"), 1, {});
    SAME(g_log, std::string("change 3;composition 1;"), "events of a composition");
    compose(u("\xe3\x81\xab\xe3\x81\xbb\xe3\x82\x93"), 3, {{0, 3, ClauseStyle::Target}});
    SAME(query(a, QCompLength), 3, "the composition's length");
    SAME(caret(a), 4, "the composition's caret");
    SAME(getClauses(a).size(), 1u, "its clauses");
    typed(u("\xe6\x97\xa5\xe6\x9c\xac"));
    SAME(text(a), std::string("a\xe6\x97\xa5\xe6\x9c\xac" "b"), "the chosen word");
    SAME(query(a, QComposing), 0, "it ended");
    cmd(a, Cmd::Undo);
    SAME(text(a), std::string("ab"), "one step of undo");
    select(a, 0, 2);
    compose(u("xy"), 1, {});
    composeEnd(false);
    SAME(text(a), std::string("ab"), "cancelled: the selected text is back");
    SAME(anchor(a), 0, "and still selected");
    SAME(caret(a), 2, "and still selected");
    SAME(query(a, QCanUndo), 0, "cancelled: nothing to undo");
    g_cancelled = 0;
    compose(u("xy"), 1, {});
    cmd(a, Cmd::End);
    SAME(g_cancelled, 1, "the input method hears that it ended");
    SAME(text(a), std::string("xy"), "and the text stays");
    compose(u("zz"), 2, {});
    compose(Str(), 0, {});
    SAME(query(a, QComposing), 0, "an empty composition is none");
    SAME(text(a), std::string("xy"), "an empty composition leaves nothing");
    setOption(a, MaxLength, 3);
    compose(u("long"), 4, {});
    SAME(text(a), std::string("xylong"), "still composing: no limit");
    composeEnd(true);
    SAME(text(a), std::string("xyl"), "the limit at the end");
    setOption(a, MaxLength, 0);

    // passwords
    setOption(a, Password, 1);
    setText(a, u("secret"), false);
    cmd(a, Cmd::SelectAll);
    g_clipboard.clear();
    g_log.clear();
    hardCommand(Cmd::Copy, false);
    check(g_clipboard.empty(), "a password is never copied");
    check(g_log.find("refused 4;") != std::string::npos, "refused: secret");
    typed(u("new"));
    SAME(query(a, QCanUndo), 0, "a password has no undo");
    measureAll(a);
    View v = view(a);
    SAME(v.chunks.size(), 1u, "a password's dots");
    SAME(v.chunks[0].text, std::string("\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2"), "a password's dots");
    check(missingGlyphs(a).find('n') == std::string::npos, "its letters aren't asked for");
    setOption(a, Password, 0);

    // read only
    setText(a, u("fixed"), false);
    setOption(a, ReadOnly, 1);
    typed(u("x"));
    compose(u("y"), 1, {});
    SAME(text(a), std::string("fixed"), "read only");
    SAME(command(a, static_cast<int>(Cmd::DeleteBack), false), static_cast<int>(NotAllowed), "read only");
    setOption(a, ReadOnly, 0);

    // Tab between fields
    const int b = make(), c = make();
    for (int f : {b, c})
        setFieldFont(f, g_font);
    setOption(a, TabStop, 1);
    setOption(b, TabStop, 3);
    setOption(c, TabStop, 2);
    setText(c, u("xx"), false);
    hardCommand(Cmd::Tab, false);
    SAME(focusedField(), c, "Tab");
    SAME(anchor(c), 0, "what is there is selected");
    hardCommand(Cmd::Tab, false);
    SAME(focusedField(), b, "Tab");
    hardCommand(Cmd::Tab, false);
    SAME(focusedField(), a, "Tab goes round");
    hardCommand(Cmd::Tab, true);
    SAME(focusedField(), b, "and back");
    destroyField(b);
    SAME(focusedField(), 0, "a destroyed field has no focus");
    SAME(getOption(b, 0), static_cast<double>(InvalidField), "a destroyed field");
    SAME(setOption(a, 99, 1), static_cast<int>(InvalidArgument), "no such option");
    destroyField(a);
    destroyField(c);
}

static void mirrored()
{
    const int a = make();
    setFieldFont(a, g_font);
    focusField(a);
    mirror(u("h"), 1, 1, 0, 1, false);
    mirror(u("he"), 2, 2, 0, 2, false);
    mirror(u("hey"), 3, 3, 0, 3, false);
    SAME(query(a, QComposing), 1, "a word is composed");
    mirror(u("hey "), 4, 4, 0, 0, false);
    SAME(text(a), std::string("hey "), "the word is there");
    SAME(query(a, QComposing), 0, "and done");
    cmd(a, Cmd::Undo);
    SAME(text(a), std::string(""), "one undo");
    setOption(a, MaxLength, 3);
    g_changed = 0;
    mirror(u("abcd"), 4, 4, 0, 0, false);
    SAME(text(a), std::string("abc"), "the limit");
    SAME(g_changed, 1, "the editor is told");
    SAME(toUtf8(g_last.text), std::string("abc"), "what it must hold");
    g_log.clear();
    mirror(u("abc\n"), 4, 4, 0, 0, false);
    check(g_log.find("submit") != std::string::npos, "a line end submits");
    SAME(text(a), std::string("abc"), "and isn't text");
    destroyField(a);
}

static void layout()
{
    const int a = make();
    setFieldFont(a, g_font);
    setOption(a, Multiline, 1);
    setSize(a, 100, 60);
    focusField(a);
    setText(a, u("aaa bbb ccc ddd\n\nzz"), false);
    measureAll(a);
    // 10 per letter, 5 per space: "aaa bbb ccc" is 100
    SAME(query(a, QLines), 4, "lines");
    SAME(query(a, QContentH), 80, "height");
    cmd(a, Cmd::Start);
    cmd(a, Cmd::LineEnd);
    SAME(caret(a), 12, "the first line's end");
    Rect r;
    rectAt(a, 12, r);
    SAME(r.y, 0 * 20, "the caret stays at that line's end");
    cmd(a, Cmd::Right);
    SAME(caret(a), 13, "right");
    select(a, 12, 12);
    rectAt(a, 12, r);
    SAME(r.y, 20, "the next line's start");
    SAME(r.x, 0, "the next line's start");
    cmd(a, Cmd::Start);
    cmd(a, Cmd::Right);
    cmd(a, Cmd::Right);
    cmd(a, Cmd::Down);
    SAME(caret(a), 14, "down");
    cmd(a, Cmd::Down);
    SAME(caret(a), 16, "down to an empty line");
    cmd(a, Cmd::Down);
    SAME(caret(a), 19, "down keeps its x");
    SAME(query(a, QScrollY), 20, "the caret is kept in view");
    g_log.clear();
    cmd(a, Cmd::Down);
    check(g_log.find("below") != std::string::npos, "below the last line");
    SAME(indexAt(a, 21, -15), 2, "a place above");
    scrollTo(a, 0, 1e6);
    SAME(query(a, QScrollY), 20, "no further than the end");

    // double and triple clicks
    scrollTo(a, 0, 0);
    pointer(a, 0, 50, 5, false);
    SAME(caret(a), 6, "a click");
    pointer(a, 2, 50, 5, false);
    pointer(a, 0, 50, 5, false);
    SAME(anchor(a), 4, "a double click");
    SAME(caret(a), 7, "a double click");
    pointer(a, 1, 85, 5, false);
    SAME(caret(a), 11, "drags words");
    pointer(a, 1, 5, 5, false);
    SAME(caret(a), 0, "backwards");
    SAME(anchor(a), 7, "backwards");
    pointer(a, 2, 5, 5, false);

    View v = view(a);
    check(v.flags & 1 && v.flags & 8, "focused, with a selection");
    SAME(v.marks.size(), 1u, "one selected part");
    SAME(v.marks[0].w, 65, "its width");
    SAME(v.chunks[0].text, std::string("aaa bbb"), "selected letters");
    SAME(v.chunks[1].text, std::string(" ccc "), "the others");

    // a long word breaks anywhere; wide letters too
    setText(a, u("abcdefghijklmnopqrstuvwxyz"), false);
    measureAll(a);
    SAME(query(a, QLines), 3, "a long word");
    setText(a, u("\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e\xe3\x81\xae\xe6\x96\x87\xe3\x80\x82"), false);
    measureAll(a);
    SAME(query(a, QLines), 2, "Japanese breaks between letters");
    rectAt(a, 4, r);
    SAME(r.y, 20, "a full stop never starts a line");

    // right to left
    setText(a, u("\xd7\xa9\xd7\x9c\xd7\x95\xd7\x9d abc"), false); // shalom abc
    measureAll(a);
    rectAt(a, 0, r);
    SAME(r.x, 100, "it starts on the right");
    cmd(a, Cmd::Start);
    cmd(a, Cmd::Left);
    SAME(caret(a), 1, "left goes on");
    SAME(query(a, QDirection), 2, "right to left");
    v = view(a);
    SAME(v.chunks.size(), 1u, "one part");
    SAME(v.chunks[0].text, std::string("abc \xd7\x9d\xd7\x95\xd7\x9c\xd7\xa9"), "drawn from left to right");
    setText(a, u("\xd8\xa8\xd9\x8a\xd8\xaa"), false); // beit
    measureAll(a);
    v = view(a);
    SAME(v.chunks[0].text, std::string("\xef\xba\x96\xef\xbb\xb4\xef\xba\x91"), "Arabic letters join");

    // one line scrolls sideways
    setOption(a, Multiline, 0);
    setText(a, u("abcdefghijklmnopqrstuvwxyz"), false);
    measureAll(a);
    SAME(query(a, QScrollX), 162, "the end in view");
    cmd(a, Cmd::Start);
    SAME(query(a, QScrollX), 0, "the start in view");
    setOption(a, Align, 2);
    setText(a, u("abc"), false);
    measureAll(a);
    rectAt(a, 0, r);
    SAME(r.x, 68, "to the right");
    setOption(a, Align, 1);
    rectAt(a, 0, r);
    SAME(std::round(r.x), 34, "in the middle");
    setOption(a, Align, 0);

    compose(u("xyz"), 3, {{0, 1, ClauseStyle::Converted}, {1, 2, ClauseStyle::Target}});
    measureAll(a);
    v = view(a);
    SAME(v.lines.size(), 2u, "two clauses");
    SAME(v.lines[1].w, 20, "the second clause");
    SAME(v.lines[1].style, 2u, "the one being changed");
    place(a, 100, 200, 2, 2, 800, 600);
    r = windowRect(caret(a), caret(a));
    SAME(r.x, 100 + 60 * 2, "the caret in the window");
    SAME(fieldAtWindow(101, 201), a, "the field under a finger");
    SAME(fieldAtWindow(99, 201), 0, "no field there");
    composeEnd(true);
    destroyField(a);
}

// Anything in any order: never a caret outside, never a crash
static void soak()
{
    std::mt19937 r(12345);
    const auto roll = [&](int n) { return static_cast<int>(r() % static_cast<unsigned>(n)); };
    const char* bits[] = {"a", "b ", " ", "\n", "\t", "\xd7\xa9\xd7\x9c", "\xd8\xa8\xd9\x8a", "\xe6\x97\xa5", "e\xcc\x81", "\xf0\x9f\x91\xa8\xe2\x80\x8d\xf0\x9f\x91\xa9", "12.5", "(x)", "\xe2\x80\x8f", "word word"};
    std::vector<int> ids;
    for (int k = 0; k < 3; k++)
    {
        ids.push_back(make());
        setFieldFont(ids.back(), g_font);
        setSize(ids.back(), 60, 45);
        setOption(ids.back(), Multiline, k != 1);
        setOption(ids.back(), TabStop, k + 1);
    }
    setOption(ids[2], Password, 1);
    bool ok = true;
    for (int n = 0; n < 60000 && ok; n++)
    {
        const int id = ids[static_cast<std::size_t>(roll(3))];
        const int size = static_cast<int>(query(id, QLength)), what = roll(14);
        switch (what)
        {
        case 0: focusField(id); break;
        case 1:
        case 2: typed(u(bits[roll(14)])); break;
        case 3: compose(u(bits[roll(14)]), roll(3), {{0, 1, ClauseStyle::Target}}); break;
        case 4: composeEnd(roll(2) != 0); break;
        case 5:
        case 6: command(id, roll(static_cast<int>(Cmd::Count)), roll(2) != 0); break;
        case 7: select(id, roll(size + 3) - 1, roll(size + 3) - 1); break;
        case 8: pointer(id, roll(3), roll(80) - 10, roll(60) - 5, roll(3) == 0); break;
        case 9: setOption(id, roll(3) == 0 ? Align : roll(2) ? Direction : MaxLength, roll(3)); break;
        case 10: setComposingRange(roll(size + 2), roll(size + 2)); break;
        case 11: hardCommand(static_cast<Cmd>(roll(static_cast<int>(Cmd::Count))), roll(2) != 0); break;
        case 12: mirror(u(bits[roll(14)]), roll(3), roll(3), 0, roll(3), roll(2) != 0); break;
        default: setOption(id, MaxLength, 0); if (size > 300) setText(id, Str(), roll(2) != 0); break;
        }
        const int now = static_cast<int>(query(id, QLength)), c = caret(id), s = anchor(id);
        ok = c >= 0 && c <= now && s >= 0 && s <= now;
        if (query(id, QComposing) > 0)
            ok = ok && query(id, QCompStart) + query(id, QCompLength) <= now;
        if (!ok)
            std::printf("step %d (%d): length %d, caret %d, anchor %d, composition %g + %g\n", n, what, now, c, s, query(id, QCompStart), query(id, QCompLength));
        if (n % 4 == 0)
            view(id);
    }
    check(ok, "60000 random steps");
    for (int id : ids)
        destroyField(id);
}

// What a browser's GameMaker writes for an emoji
static void halves()
{
    check(u("a\xed\xa0\xbd\xed\xb8\x80z") == U"a\U0001F600z", "two halves are one letter");
    check(u("\xed\xa0\xbdz") == U"\ufffdz", "half a letter");
    check(u("\xed\xb8\x80") == U"\ufffd", "the other half");
}

int main(int argc, char** argv)
{
    halves();
    g_font = createFont(20, false);
    if (argc > 1)
        unicodeTests(argv[1]);
    editing();
    mirrored();
    layout();
    soak();
    destroyAll();

    const int big = make();
    g_font = createFont(20, false);
    setFieldFont(big, g_font);
    setOption(big, Multiline, 1);
    setSize(big, 400, 300);
    Str s;
    while (s.size() < 100000)
        s += u("The quick brown fox jumps over the lazy dog. ");
    setText(big, s, false);
    measureAll(big);
    focusField(big);
    double t = now();
    for (int i = 0; i < 50; i++)
    {
        typed(u("a"));
        view(big);
    }
    std::printf("a letter in a text of 100000: %.2f ms\n", (now() - t) * 1000 / 50);
    destroyAll();
    std::printf("%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
