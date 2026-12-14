// Where every letter is: line breaks, both writing directions, scrolling, the mouse, and what GML draws.
#include "ti_field.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace gmtextinput
{

namespace
{

constexpr double kCaretRoom = 2; // behind the last letter, for the caret

int g_nextFont = 1;

Font& fontOf(const Field& f)
{
    static Font none;
    const auto i = g_fonts.find(f.font);
    return i == g_fonts.end() ? none : i->second;
}

bool hidden(char32_t c) { return (c >= 0x200b && c <= 0x200f) || (c >= 0x202a && c <= 0x202e) || (c >= 0x2060 && c <= 0x2069) || c == 0xfeff; }

// The width of a letter; c becomes what is really drawn (0: nothing)
float measure(Field& f, const Font& font, char32_t& c, char32_t typed)
{
    if (c == 0 || hidden(c) || c == '\n')
    {
        c = 0;
        return 0;
    }
    const float known = font.advance.get(c);
    if (known >= 0)
        return known;
    const bool markOnly = wordClass(typed) == Word::Mark || (typed >= 0x1f3fb && typed <= 0x1f3ff); // and skin colours
    const char32_t tries[] = {c, typed, 0x25a1, '?'};
    for (int i = 0; i < 4; i++)
    {
        const char32_t t = tries[i];
        if (markOnly && i >= 2)
            break;
        const float w = font.advance.get(t);
        if (w == Widths::kUnknown)
        {
            f.missing.insert(t);
            return static_cast<float>(font.line * (isWide(t) ? 1 : 0.5)); // until GML has measured it
        }
        if (w >= 0)
        {
            c = t;
            return w;
        }
    }
    c = 0; // the font has neither this letter nor anything to show instead
    return 0;
}

double tabWidth(const Field& f, double x)
{
    const Font& font = fontOf(f);
    const float space = font.advance.get(U' ');
    const double one = space > 0 ? static_cast<double>(space) : font.line * 0.3, stop = std::max(1.0, f.option[TabWidth] * one);
    const double gap = (std::floor(x / stop + 1e-6) + 1) * stop - x;
    return gap < one ? gap + stop : gap; // it never looks like less than a space
}

double kerning(Field& f, const Font& font, char32_t a, char32_t b)
{
    if (!font.pairs || a == 0 || b == 0 || a == '\t' || b == '\t' || isWide(a) || isWide(b))
        return 0;
    const u64 key = static_cast<u64>(a) << 32 | b;
    const auto k = font.kerning.find(key);
    if (k != font.kerning.end())
        return static_cast<double>(k->second);
    if (font.advance.get(a) != Widths::kUnknown && font.advance.get(b) != Widths::kUnknown)
        f.missing.insert(key);
    return 0;
}

bool spaceLike(char32_t c) { return c == ' ' || c == '\t' || c == 0x3000; }

// The letters of a line, from left to right
struct Letter
{
    int index;
    int level;
    double x, w;
};
void lettersOf(Field& f, const Line& line, std::vector<Letter>& out)
{
    out.clear();
    const Paragraph& p = f.paras[at(line.para)];
    const Font& font = fontOf(f);
    const int n = line.end - line.start;
    std::vector<int> order;
    int trail = line.end;
    if (!p.plain)
    {
        visualOrder(f.levels, line.start, line.end, p.base, f.text.data(), order);
        while (trail > line.start && spaceLike(f.text[at(trail - 1)]))
            trail--;
    }
    const double room = std::max(f.width, f.contentW), free = std::max(0.0, room - line.width - (f.on(Multiline) && f.on(Wrap) ? 0 : kCaretRoom));
    const int align = f.opt(Align);
    double x = align == 1 ? free / 2 : align == 2 || (align == 0 && p.base) ? free : 0;
    if (align == 1 && f.contentW > f.width)
        x = std::max(0.0, (f.width - line.width) / 2); // longer than the box: from the left
    char32_t before = 0;
    out.reserve(at(n));
    const double start = x;
    for (int k = 0; k < n; k++)
    {
        const int i = p.plain ? line.start + k : order[at(k)];
        const char32_t c = f.shown[at(i)];
        double w = static_cast<double>(f.advance[at(i)]);
        if (c == '\t')
            w = tabWidth(f, x - start);
        else if (c)
            x += kerning(f, font, before, c);
        const char32_t t = f.text[at(i)];
        const int level = p.plain ? 0 : (i >= trail || t == '\t') ? p.base : f.levels[at(i)];
        out.push_back({i, level, x, w});
        x += w;
        if (c)
            before = c;
    }
}

void rebuild(Field& f)
{
    f.stale = false;
    f.lines.clear();
    f.paras.clear();
    f.missing.clear();
    f.levels.clear();
    const int n = f.size();
    const bool secret = f.on(Password);
    const bool both = f.opt(Direction) == 2 || (!secret && hasRtl(f.text.data(), f.text.size()));
    const Font& font = fontOf(f);
    f.shown.resize(at(n));
    f.advance.resize(at(n));
    if (both)
        f.levels.resize(at(n));
    const bool wrap = f.on(Multiline) && f.on(Wrap);
    f.contentW = 0;
    std::vector<char32_t> shaped;
    std::vector<unsigned char> levels;
    for (int a = 0; a <= n;)
    {
        int b = a;
        while (b < n && f.text[at(b)] != '\n')
            b++;
        Paragraph p;
        p.start = a;
        p.end = b;
        if (both)
        {
            if (secret)
            {
                p.base = f.opt(Direction) == 2;
                levels.assign(at(b - a), static_cast<unsigned char>(p.base));
            }
            else
                bidiLevels(f.text.data() + a, b - a, f.opt(Direction), levels, p.base);
            std::copy(levels.begin(), levels.end(), f.levels.begin() + a);
            p.plain = p.base == 0 && std::all_of(levels.begin(), levels.end(), [](unsigned char l) { return l == 0; });
            if (!secret)
            {
                shape(f.text.data() + a, b - a, shaped);
                std::copy(shaped.begin(), shaped.end(), f.shown.begin() + a);
            }
        }
        else if (!secret)
            std::copy(f.text.begin() + a, f.text.begin() + b, f.shown.begin() + a);
        for (int i = a; i < b; i++)
        {
            char32_t& c = f.shown[at(i)];
            if (secret)
                c = isGraphemeBreak(f.text, i) ? f.mask : 0;
            if (c == '\t')
            {
                f.advance[at(i)] = 0;
                continue;
            }
            f.advance[at(i)] = measure(f, font, c, secret ? f.mask : f.text[at(i)]);
        }
        if (b < n)
        {
            f.shown[at(b)] = 0;
            f.advance[at(b)] = 0;
        }
        const int para = static_cast<int>(f.paras.size());
        f.paras.push_back(p);

        // lines: as many words as fit. Spaces at the end of a line may stand outside
        int start = a, lastBreak = -1;
        double x = 0, inked = 0, breakInked = 0;
        char32_t before = 0;
        for (int i = a; i < b;)
        {
            const int next = wrap || both ? std::min(b, nextGrapheme(f.text, i)) : i + 1;
            double w = 0;
            for (int k = i; k < next; k++)
            {
                const char32_t c = f.shown[at(k)];
                if (c == '\t')
                    w += tabWidth(f, x + w);
                else if (c)
                {
                    w += static_cast<double>(f.advance[at(k)]) + kerning(f, font, before, c);
                    before = c;
                }
            }
            const bool space = spaceLike(f.text[at(i)]);
            if (wrap && !space && x + w > f.width + 0.01 && i > start)
            {
                const int cut = lastBreak > start ? lastBreak : i;
                f.lines.push_back({start, cut, cut, para, lastBreak > start ? breakInked : inked});
                start = i = cut;
                lastBreak = -1;
                x = inked = 0;
                before = 0;
                continue;
            }
            x += w;
            if (!space)
                inked = x;
            i = next;
            if (wrap && i < b && canBreakLine(f.text, i))
            {
                lastBreak = i;
                breakInked = inked;
            }
        }
        f.lines.push_back({start, b, b < n ? b + 1 : b, para, wrap ? inked : x});
        a = b + 1;
    }
    for (const Line& l : f.lines)
        f.contentW = std::max(f.contentW, l.width + (wrap ? 0 : kCaretRoom));
}

double topOf(const Field& f) { return f.on(Multiline) ? 0 : (f.height - lineHeight(f)) / 2; }

void clampScroll(Field& f)
{
    const double high = static_cast<double>(f.lines.size()) * lineHeight(f);
    f.scrollX = std::clamp(f.scrollX, 0.0, std::max(0.0, f.contentW - f.width));
    f.scrollY = f.on(Multiline) ? std::clamp(f.scrollY, 0.0, std::max(0.0, high - f.height)) : 0;
}

void followCaret(Field& f)
{
    const int line = lineOf(f, f.caret, f.after);
    const double h = lineHeight(f), y = line * h;
    if (f.on(Multiline))
    {
        if (y < f.scrollY)
            f.scrollY = y;
        else if (y + h > f.scrollY + f.height)
            f.scrollY = y + h - f.height;
    }
    if (f.contentW > f.width)
    {
        const double x = xInLine(f, line, f.caret, f.after);
        if (x < f.scrollX)
            f.scrollX = std::max(0.0, x - f.width * 0.15); // some of what comes before stays in view
        else if (x + kCaretRoom > f.scrollX + f.width)
            f.scrollX = x + kCaretRoom - f.width;
    }
}

struct Writer
{
    unsigned char* p;
    std::size_t size, at = 0;
    void raw(const void* d, std::size_t n)
    {
        if (at + n <= size)
            std::memcpy(p + at, d, n);
        at += n;
    }
    void f(double v)
    {
        const float x = static_cast<float>(v);
        raw(&x, 4);
    }
    void u(u32 v) { raw(&v, 4); }
};

} // namespace

double lineHeight(const Field& f) { return fontOf(f).line; }

void update(Field& f)
{
    const bool was = f.stale;
    if (was)
        rebuild(f);
    if (f.follow)
    {
        f.follow = false;
        followCaret(f);
        clampScroll(f);
    }
    else if (was)
        clampScroll(f);
}

int lineOf(const Field& f, int index, bool after)
{
    const auto i = std::upper_bound(f.lines.begin(), f.lines.end(), index, [](int v, const Line& l) { return v < l.start; });
    int line = std::max(0, static_cast<int>(i - f.lines.begin()) - 1);
    if (after && line > 0 && f.lines[at(line)].start == index && f.lines[at(line - 1)].end == index)
        line--; // the end of a wrapped line, not the start of the next
    return line;
}

double xInLine(const Field& cf, int line, int index, bool after)
{
    Field& f = const_cast<Field&>(cf); // pairs of letters without a width are noted
    const Line& l = f.lines[at(line)];
    std::vector<Letter> letters;
    lettersOf(f, l, letters);
    if (letters.empty())
    {
        const Paragraph& p = f.paras[at(l.para)];
        const double room = std::max(f.width, f.contentW) - kCaretRoom;
        const int align = f.opt(Align);
        return align == 1 ? f.width / 2 : align == 2 || (align == 0 && p.base) ? std::max(0.0, room) : 0;
    }
    const bool trailing = index >= l.end || (after && index > l.start);
    const int want = std::clamp(trailing ? index - 1 : index, l.start, l.end - 1);
    for (const Letter& g : letters)
        if (g.index == want)
            return trailing != ((g.level & 1) != 0) ? g.x + g.w : g.x;
    return 0;
}

int indexInLine(const Field& cf, int line, double x, bool* after)
{
    Field& f = const_cast<Field&>(cf);
    const Line& l = f.lines[at(line)];
    if (after)
        *after = false;
    std::vector<Letter> letters;
    lettersOf(f, l, letters);
    const Letter* hit = nullptr;
    bool right = false;
    for (const Letter& g : letters)
    {
        if (g.w <= 0)
            continue;
        hit = &g;
        right = x >= g.x + g.w / 2;
        if (x < g.x + g.w)
            break;
    }
    if (!hit)
        return l.start;
    int from = hit->index;
    while (from > l.start && !isGraphemeBreak(f.text, from))
        from--;
    const int to = std::min(l.end, nextGrapheme(f.text, from));
    const bool trailing = right != ((hit->level & 1) != 0);
    if (after)
        *after = trailing;
    return trailing ? to : from;
}

bool rtlAt(const Field& f, int index)
{
    if (f.levels.empty())
        return f.opt(Direction) == 2;
    if (index < f.size() && f.text[at(index)] != '\n' && !spaceLike(f.text[at(index)]))
        return f.levels[at(index)] & 1;
    if (index > 0 && f.text[at(index - 1)] != '\n')
        return f.levels[at(index - 1)] & 1;
    for (const Paragraph& p : f.paras)
        if (index <= p.end)
            return p.base != 0;
    return false;
}

// Of a place (from == to) or of the first line of a part, in the field, scrolled
Rect rectOf(Field& f, int from, int to)
{
    update(f);
    const double h = lineHeight(f), top = topOf(f);
    if (from >= to)
    {
        const int line = lineOf(f, from, from == f.caret && f.after);
        const double x = xInLine(f, line, from, from == f.caret && f.after);
        return {x - f.scrollX, line * h + top - f.scrollY, 1, h};
    }
    const int line = lineOf(f, from, false);
    std::vector<Letter> letters;
    lettersOf(f, f.lines[at(line)], letters);
    double a = 1e9, b = -1e9;
    for (const Letter& g : letters)
        if (g.index >= from && g.index < to)
        {
            a = std::min(a, g.x);
            b = std::max(b, g.x + g.w);
        }
    if (b < a)
        a = b = xInLine(f, line, from, false);
    return {a - f.scrollX, line * h + top - f.scrollY, b - a, h};
}

// ---------------------------------------------------------------------------------------------------------------------
// From GML
// ---------------------------------------------------------------------------------------------------------------------
int createFont(double line, bool pairs)
{
    Scope s(0);
    const int id = g_nextFont++;
    Font& font = g_fonts[id];
    font.line = line > 0 && line < 100000 ? line : 20;
    font.pairs = pairs;
    return id;
}

namespace
{
void fontChanged(int font)
{
    for (auto& p : g_fields)
        if (p.second->font == font)
        {
            p.second->stale = true;
            mark(*p.second, kView);
        }
}
}

int setFontLine(int font, double line)
{
    Scope s(0);
    const auto i = g_fonts.find(font);
    if (i == g_fonts.end() || !(line > 0 && line < 100000))
        return InvalidArgument;
    if (i->second.line != line)
    {
        i->second.line = line;
        fontChanged(font);
    }
    return Ok;
}

int setGlyphs(int font, const float* records, int count)
{
    Scope s(0);
    const auto i = g_fonts.find(font);
    if (i == g_fonts.end() || count < 0)
        return InvalidArgument;
    for (int k = 0; k < count; k++)
    {
        const float a = records[k * 3], b = records[k * 3 + 1], w = records[k * 3 + 2];
        if (!(a >= 1 && a < 1114112 && b >= 0 && b < 1114112 && w > -10000 && w < 10000))
            continue;
        if (b >= 2)
            i->second.kerning[static_cast<u64>(a) << 32 | static_cast<u64>(b)] = w;
        else
            i->second.advance.set(static_cast<char32_t>(a), w);
    }
    fontChanged(font);
    return Ok;
}

int setFieldFont(int id, int font)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    if (!g_fonts.count(font))
        return InvalidArgument;
    if (s.f->font != font)
    {
        s.f->font = font;
        s.f->stale = s.f->follow = true;
        mark(*s.f, kView);
    }
    return Ok;
}

std::string missingGlyphs(int id)
{
    Scope s(id);
    if (!s)
        return "";
    update(*s.f);
    Str out;
    int count = 0;
    for (u64 k : s.f->missing)
    {
        if (++count > 2000)
            break;
        if (k >> 32)
        {
            out += static_cast<char32_t>(k >> 32);
            out += static_cast<char32_t>(k & 0xffffffff);
        }
        else
        {
            out += static_cast<char32_t>(k);
            out += U'\u0001';
        }
    }
    return toUtf8(out);
}

int setSize(int id, double w, double h)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    if (!(w > 0 && w < 1e6 && h > 0 && h < 1e6))
        return InvalidArgument;
    Field& f = *s.f;
    if (f.width != w || f.height != h)
    {
        f.width = w;
        f.height = h;
        f.stale = f.follow = true;
        mark(f, kView);
    }
    return Ok;
}

int place(int id, double x, double y, double sx, double sy, double windowW, double windowH)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    if (!(std::fabs(x) < 1e7 && std::fabs(y) < 1e7 && sx > 0 && sx < 1e4 && sy > 0 && sy < 1e4 && windowW >= 0 && windowH >= 0))
        return InvalidArgument;
    Field& f = *s.f;
    const bool first = f.placedTime < 0;
    f.placedTime = now();
    if (!first && f.placeX == x && f.placeY == y && f.scaleX == sx && f.scaleY == sy && f.windowW == windowW && f.windowH == windowH)
        return Ok;
    f.placeX = x;
    f.placeY = y;
    f.scaleX = sx;
    f.scaleY = sy;
    f.windowW = windowW;
    f.windowH = windowH;
    if (focusId() == id)
        later([] { platform::moved(); });
    return Ok;
}

int scrollTo(int id, double x, double y)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    if (x != x || y != y)
        return InvalidArgument;
    Field& f = *s.f;
    update(f);
    const double ox = f.scrollX, oy = f.scrollY;
    f.scrollX = x;
    f.scrollY = y;
    clampScroll(f);
    if (ox != f.scrollX || oy != f.scrollY)
        mark(f, kView);
    return Ok;
}

bool rectAt(int id, int index, Rect& out)
{
    Scope s(id);
    if (!s)
        return false;
    index = std::clamp(index, 0, s.f->size());
    out = rectOf(*s.f, index, index);
    return true;
}

namespace
{
int indexAtPoint(Field& f, double x, double y, bool* after)
{
    update(f);
    const int line = std::clamp(static_cast<int>(std::floor((y - topOf(f) + f.scrollY) / lineHeight(f))), 0, static_cast<int>(f.lines.size()) - 1);
    return indexInLine(f, line, x + f.scrollX, after);
}
}

int indexAt(int id, double x, double y)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    if (!(std::fabs(x) < 1e8 && std::fabs(y) < 1e8))
        return InvalidArgument;
    return indexAtPoint(*s.f, x, y, nullptr);
}

// One click places the caret, two take a word, three the paragraph; dragging goes on in the same steps
int pointer(int id, int phase, double x, double y, bool extend)
{
    Scope s(id);
    if (!s)
        return InvalidField;
    if (phase < 0 || phase > 2 || !(std::fabs(x) < 1e8 && std::fabs(y) < 1e8))
        return InvalidArgument;
    Field& f = *s.f;
    const auto what = static_cast<Pointer>(phase);
    if (what == Pointer::Release)
    {
        f.dragging = false;
        return Ok;
    }
    if (what == Pointer::Drag && !f.dragging)
        return Ok;
    if (f.composing)
    {
        stopComposition(f, true);
        later([] { platform::cancelComposition(true); });
    }
    bool after = false;
    const int i = indexAtPoint(f, x, y, &after);
    const auto unitAt = [&](int k, int& from, int& to) {
        if (f.clicks == 2)
        {
            from = wordStart(f, k);
            to = wordEnd(f, k);
        }
        else
        {
            from = to = k;
            while (from > 0 && f.text[at(from - 1)] != '\n')
                from--;
            while (to < f.size() && f.text[at(to)] != '\n')
                to++;
            if (f.clicks == 3 && to < f.size())
                to++; // with its line end
        }
    };
    if (what == Pointer::Press)
    {
        const double t = now();
        const bool again = !extend && t - f.clickTime < 0.45 && std::fabs(x - f.clickX) < 8 && std::fabs(y - f.clickY) < 8;
        f.clicks = again ? f.clicks % 3 + 1 : 1;
        f.clickTime = t;
        f.clickX = x;
        f.clickY = y;
        f.dragging = true;
        f.goal = -1;
        setFocus(id, false);
        if (f.clicks == 1)
        {
            moveCaret(f, i, extend, after);
            f.unitStart = f.unitEnd = f.anchor;
        }
        else
        {
            unitAt(i, f.unitStart, f.unitEnd);
            if (f.anchor != f.unitStart || f.caret != f.unitEnd)
                mark(f, kSelection);
            f.anchor = f.unitStart;
            f.caret = f.unitEnd;
            f.after = true;
        }
        return Ok;
    }
    if (f.clicks <= 1)
    {
        moveCaret(f, i, true, after);
        return Ok;
    }
    int from = 0, to = 0;
    unitAt(i, from, to);
    const int anchor = from < f.unitStart ? f.unitEnd : f.unitStart, caret = from < f.unitStart ? from : std::max(to, f.unitEnd);
    if (f.anchor != anchor || f.caret != caret)
        mark(f, kSelection);
    f.anchor = anchor;
    f.caret = caret;
    f.after = true;
    return Ok;
}

// What GML draws (GMTextInput_Tools.gml reads it; docs/VIEW.md): numbers are little endian, 4 bytes
std::size_t writeView(int id, unsigned char* out, std::size_t size)
{
    Scope s(id);
    if (!s)
        return 0;
    Field& f = *s.f;
    update(f);
    Writer w{out, size};
    const double h = lineHeight(f), top = topOf(f);
    const int count = static_cast<int>(f.lines.size());
    const Rect caret = rectOf(f, f.caret, f.caret);
    const int a = f.selStart(), b = f.selEnd();
    const bool focused = focusId() == id;
    w.f(std::clamp(caret.x, 0.0, std::max(0.0, f.width - 1)));
    w.f(caret.y);
    w.f(h);
    w.f(f.scrollX);
    w.f(f.scrollY);
    w.f(f.contentW);
    w.f(count * h);
    w.u((focused ? 1u : 0) | (f.composing ? 2u : 0) | (f.text.empty() ? 4u : 0) | (a != b ? 8u : 0) | (rtlAt(f, f.caret) ? 16u : 0)
        | (caret.y + h > 0.5 && caret.y < f.height - 0.5 && caret.x > -1 && caret.x <= f.width + kCaretRoom ? 32u : 0));

    const int first = std::clamp(static_cast<int>(std::floor((f.scrollY - top) / h)), 0, count - 1);
    const int last = std::clamp(static_cast<int>(std::floor((f.scrollY - top + f.height) / h)), 0, count - 1);
    struct Mark
    {
        double x, y, w;
        u32 style;
    };
    struct Chunk
    {
        double x, y;
        u32 selected;
        Str text;
    };
    std::vector<Mark> marks, lines;
    std::vector<Chunk> chunks;
    std::vector<Letter> letters;
    const int compEnd = f.compStart + f.compLength;
    const auto styleOf = [&](int i) -> int {
        if (!f.composing || i < f.compStart || i >= compEnd)
            return -1;
        for (const Clause& c : f.clauses)
            if (i - f.compStart >= c.start && i - f.compStart < c.start + c.length)
                return static_cast<int>(c.style);
        return 0;
    };
    for (int n = first; n <= last; n++)
    {
        const Line& l = f.lines[at(n)];
        lettersOf(f, l, letters);
        const double y = n * h + top - f.scrollY;
        bool open = false;
        int clauseBefore = -1;
        double end = 0;
        for (const Letter& g : letters)
        {
            const double x = g.x - f.scrollX;
            const bool seen = x + g.w > -h && x < f.width + h;
            const u32 selected = g.index >= a && g.index < b;
            end = x + g.w;
            if (!seen)
            {
                open = false;
                clauseBefore = -1;
                continue;
            }
            if (selected && g.w > 0)
            {
                if (!marks.empty() && marks.back().y == y && std::fabs(marks.back().x + marks.back().w - x) < 1.5)
                    marks.back().w = x + g.w - marks.back().x;
                else
                    marks.push_back({x, y, g.w, 0});
            }
            const int style = styleOf(g.index);
            if (style >= 0 && g.w > 0)
            {
                // each clause has its own line
                int clause = 1000;
                for (std::size_t k = 0; k < f.clauses.size(); k++)
                    if (g.index - f.compStart >= f.clauses[k].start && g.index - f.compStart < f.clauses[k].start + f.clauses[k].length)
                        clause = static_cast<int>(k);
                if (clause == clauseBefore && !lines.empty())
                    lines.back().w = x + g.w - lines.back().x;
                else
                    lines.push_back({x, y + h, g.w, static_cast<u32>(style)});
                clauseBefore = clause;
            }
            else if (style < 0)
                clauseBefore = -1;
            const char32_t c = f.shown[at(g.index)];
            if (c == '\t')
                open = false;
            else if (c)
            {
                // GameMaker's fonts stop at 65535: the others (emoji) come alone, the game may have pictures for them
                if (!open || c >= 0x10000 || chunks.back().selected != selected)
                    chunks.push_back({x, y, selected, Str()});
                chunks.back().text += g.level & 1 ? mirrored(c) : c;
                open = c < 0x10000;
            }
        }
        if (l.next > l.end && l.end >= a && l.end < b) // the line end is selected too
        {
            const double x = letters.empty() ? xInLine(f, n, l.start, false) - f.scrollX : end;
            if (!marks.empty() && marks.back().y == y && std::fabs(marks.back().x + marks.back().w - x) < 1.5)
                marks.back().w += h * 0.3;
            else
                marks.push_back({x, y, h * 0.3, 0});
        }
    }
    w.u(static_cast<u32>(marks.size()));
    w.u(static_cast<u32>(lines.size()));
    w.u(static_cast<u32>(chunks.size()));
    for (const Mark& m : marks)
    {
        w.f(m.x);
        w.f(m.y);
        w.f(m.w);
    }
    for (const Mark& m : lines)
    {
        w.f(m.x);
        w.f(m.y);
        w.f(m.w);
        w.u(m.style);
    }
    for (const Chunk& c : chunks)
    {
        w.f(c.x);
        w.f(c.y);
        w.u(c.selected);
        const std::string t = toUtf8(c.text);
        w.raw(t.c_str(), t.size() + 1);
    }
    return w.at;
}

// ---------------------------------------------------------------------------------------------------------------------
// From the platforms
// ---------------------------------------------------------------------------------------------------------------------
Rect windowRect(int from, int to)
{
    Scope s(-1);
    if (!s)
        return {};
    Field& f = *s.f;
    from = std::clamp(from, 0, f.size());
    to = std::clamp(to, from, f.size());
    Rect r = rectOf(f, from, to);
    r.x = std::clamp(r.x, 0.0, f.width);
    r.y = std::clamp(r.y, -r.h, f.height);
    return {f.placeX + r.x * f.scaleX, f.placeY + r.y * f.scaleY, r.w * f.scaleX, r.h * f.scaleY};
}

int windowIndex(double x, double y)
{
    Scope s(-1);
    if (!s)
        return 0;
    return indexAtPoint(*s.f, (x - s.f->placeX) / s.f->scaleX, (y - s.f->placeY) / s.f->scaleY, nullptr);
}

}
