// Unicode: conversions, letters as people see them (UAX 29), words, line breaks, joined Arabic letters, writing directions.
#include "ti_core.h"
#include "ti_unicode_data.h"

#include "gmtextinput_sheenbidi.h"

#include <algorithm>
#include <iterator>

namespace gmtextinput
{

namespace
{

enum Gcb { Other, CR, LF, Control, Extend, ZWJ, Regional, Prepend, SpacingMark, L, V, T, LV, LVT };

unsigned props(char32_t c)
{
    if (c >= 0x110000)
        return 0;
    const auto* end = std::end(kRanges);
    const auto* r = std::upper_bound(std::begin(kRanges), end, c, [](char32_t a, const auto& b) { return a < b.c; });
    return r == std::begin(kRanges) ? 0 : (r - 1)->v;
}
int gcb(unsigned p) { return static_cast<int>(p & 15); }
int incb(unsigned p) { return static_cast<int>((p >> 5) & 3); } // 1 linker, 2 consonant, 3 extend

const char32_t* kNoStart = U"!%),.:;?]}\u00a2\u00b0\u2019\u201d\u2026\u3001\u3002\u3003\u3005\u3009\u300b\u300d\u300f\u3011\u3015\u3017\u301b\u301c"
                           U"\u3041\u3043\u3045\u3047\u3049\u3063\u3083\u3085\u3087\u308e\u309b\u309c\u309d\u309e\u30a1\u30a3\u30a5\u30a7\u30a9\u30c3\u30e3"
                           U"\u30e5\u30e7\u30ee\u30f5\u30f6\u30fb\u30fc\u30fd\u30fe\uff01\uff05\uff09\uff0c\uff0e\uff1a\uff1b\uff1f\uff3d\uff5d\uff61\uff63\uff64\uff65\uff70\uff9e\uff9f";
const char32_t* kNoEnd = U"$([{\u00a3\u00a5\u2018\u201c\u3008\u300a\u300c\u300e\u3010\u3014\u3016\u301a\uff04\uff08\uff3b\uff5b\uff62\uffe5";
bool in(const char32_t* set, char32_t c)
{
    for (; *set; set++)
        if (*set == c)
            return true;
    return false;
}

const unsigned short* arabic(char32_t c)
{
    if (c < 0x621 || c > 0x6ff)
        return nullptr;
    for (const auto& r : kArabic)
        if (r[0] == c)
            return r;
    return nullptr;
}

} // namespace

// ---------------------------------------------------------------------------------------------------------------------
// Conversions. Wrong input becomes U+FFFD, never an error
// ---------------------------------------------------------------------------------------------------------------------
Str fromUtf8(const char* s, std::size_t n)
{
    Str out;
    out.reserve(n);
    const auto* p = reinterpret_cast<const unsigned char*>(s);
    for (std::size_t i = 0; i < n;)
    {
        unsigned char c = p[i++];
        if (c < 0x80)
        {
            out += static_cast<char32_t>(c);
            continue;
        }
        int more = c >= 0xf0 && c < 0xf5 ? 3 : c >= 0xe0 && c < 0xf0 ? 2 : c >= 0xc2 && c < 0xe0 ? 1 : 0;
        char32_t v = more == 3 ? c & 7u : more == 2 ? c & 15u : c & 31u;
        bool good = more > 0;
        for (int k = 0; k < more; k++)
        {
            if (i >= n || (p[i] & 0xc0) != 0x80)
            {
                good = false;
                break;
            }
            v = v << 6 | (p[i++] & 63u);
        }
        // a browser's GameMaker writes a letter above U+FFFF as two halves of three bytes
        if (good && v >= 0xd800 && v < 0xdc00 && i + 2 < n && p[i] == 0xed && p[i + 1] >= 0xb0 && p[i + 1] < 0xc0 && (p[i + 2] & 0xc0) == 0x80)
        {
            out += 0x10000 + ((v - 0xd800) << 10) + ((p[i + 1] & 0xfu) << 6 | (p[i + 2] & 63u));
            i += 3;
            continue;
        }
        if (good && ((more == 2 && v < 0x800) || (more == 3 && (v < 0x10000 || v > 0x10ffff)) || (v >= 0xd800 && v < 0xe000)))
            good = false;
        out += good ? v : U'\ufffd';
    }
    return out;
}

int utf8Length(char32_t c) { return c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4; }

std::string toUtf8(const char32_t* s, std::size_t n)
{
    std::string out;
    out.reserve(n + n / 2);
    for (std::size_t i = 0; i < n; i++)
    {
        char32_t c = static_cast<char32_t>(s[i]);
        if (c == 0)
            continue; // a GameMaker string ends there
        if (c < 0x80)
            out += static_cast<char>(c);
        else if (c < 0x800)
        {
            out += static_cast<char>(0xc0 | c >> 6);
            out += static_cast<char>(0x80 | (c & 63));
        }
        else if (c < 0x10000)
        {
            out += static_cast<char>(0xe0 | c >> 12);
            out += static_cast<char>(0x80 | (c >> 6 & 63));
            out += static_cast<char>(0x80 | (c & 63));
        }
        else
        {
            out += static_cast<char>(0xf0 | c >> 18);
            out += static_cast<char>(0x80 | (c >> 12 & 63));
            out += static_cast<char>(0x80 | (c >> 6 & 63));
            out += static_cast<char>(0x80 | (c & 63));
        }
    }
    return out;
}

Str fromUtf16(const char16_t* s, std::size_t n)
{
    Str out;
    out.reserve(n);
    for (std::size_t i = 0; i < n; i++)
    {
        char32_t c = static_cast<char32_t>(s[i]);
        if (c >= 0xd800 && c < 0xdc00 && i + 1 < n && s[i + 1] >= 0xdc00 && s[i + 1] < 0xe000)
            c = 0x10000 + ((c - 0xd800) << 10) + (s[++i] - 0xdc00u);
        else if (c >= 0xd800 && c < 0xe000)
            c = 0xfffd;
        out += c;
    }
    return out;
}

std::u16string toUtf16(const Str& s)
{
    std::u16string out;
    out.reserve(s.size());
    for (char32_t c : s)
    {
        if (c >= 0x10000)
        {
            out += static_cast<char16_t>(0xd800 + ((c - 0x10000) >> 10));
            out += static_cast<char16_t>(0xdc00 + ((c - 0x10000) & 0x3ff));
        }
        else
            out += static_cast<char16_t>(c);
    }
    return out;
}

int toUtf16Index(const Str& s, int index)
{
    int n = 0;
    for (int i = 0; i < index && i < static_cast<int>(s.size()); i++)
        n += s[static_cast<std::size_t>(i)] >= 0x10000 ? 2 : 1;
    return n;
}

int fromUtf16Index(const Str& s, int index)
{
    int i = 0;
    for (int n = 0; i < static_cast<int>(s.size()); i++)
    {
        n += s[static_cast<std::size_t>(i)] >= 0x10000 ? 2 : 1;
        if (n > index)
            break;
    }
    return i;
}

void wipe(Str& s)
{
    volatile char32_t* p = s.data();
    for (std::size_t i = 0; i < s.size(); i++)
        p[i] = 0;
    s.clear();
}

// ---------------------------------------------------------------------------------------------------------------------
// Letters, words, lines
// ---------------------------------------------------------------------------------------------------------------------
Word wordClass(char32_t c) { return static_cast<Word>(props(c) >> 7 & 7); }
bool isWide(char32_t c) { return (props(c) & 1024) != 0; }
bool isPictograph(char32_t c) { return c > 0xff && (props(c) & 16) != 0; }

bool isGraphemeBreak(const Str& s, int at)
{
    const int n = static_cast<int>(s.size());
    if (at <= 0 || at >= n)
        return true;
    const auto i = static_cast<std::size_t>(at);
    if (s[i] < 0x300 && s[i - 1] < 0x300)
        return !(s[i - 1] == '\r' && s[i] == '\n');
    const unsigned pa = props(s[i - 1]), pb = props(s[i]);
    const int a = gcb(pa), b = gcb(pb);
    if (a == CR && b == LF)
        return false;
    if (a == Control || a == CR || a == LF || b == Control || b == CR || b == LF)
        return true;
    if (a == L && (b == L || b == V || b == LV || b == LVT))
        return false;
    if ((a == LV || a == V) && (b == V || b == T))
        return false;
    if ((a == LVT || a == T) && b == T)
        return false;
    if (b == Extend || b == ZWJ || b == SpacingMark || a == Prepend)
        return false;
    if (incb(pb) == 2) // Indic conjuncts
    {
        bool linker = false;
        for (std::size_t k = i; k-- > 0;)
        {
            const int x = incb(props(s[k]));
            if (x == 1)
                linker = true;
            else if (x == 2)
            {
                if (linker)
                    return false;
                break;
            }
            else if (x != 3)
                break;
        }
    }
    if (a == ZWJ && (pb & 16)) // joined emoji
        for (std::size_t k = i - 1; k-- > 0;)
        {
            const unsigned p = props(s[k]);
            if (gcb(p) == Extend)
                continue;
            if (p & 16)
                return false;
            break;
        }
    if (a == Regional && b == Regional) // flags
    {
        int count = 0;
        for (std::size_t k = i; k-- > 0 && gcb(props(s[k])) == Regional;)
            count++;
        return count % 2 == 0;
    }
    return true;
}

int nextGrapheme(const Str& s, int i)
{
    const int n = static_cast<int>(s.size());
    if (i >= n)
        return n;
    do
        i++;
    while (!isGraphemeBreak(s, i));
    return i;
}

int prevGrapheme(const Str& s, int i)
{
    if (i <= 0)
        return 0;
    do
        i--;
    while (!isGraphemeBreak(s, i));
    return i;
}

bool canBreakLine(const Str& s, int at)
{
    if (at <= 0 || at >= static_cast<int>(s.size()))
        return true;
    const auto i = static_cast<std::size_t>(at);
    const char32_t a = s[i - 1], b = s[i];
    const auto plain = [](char32_t c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); };
    if (plain(a) && plain(b))
        return false;
    if (b == ' ' || b == '\t' || b == 0x3000)
        return false; // spaces stay at the end of their line
    if (a == 0xa0 || b == 0xa0 || a == 0x2060 || b == 0x2060)
        return false;
    if (a == ' ' || a == '\t' || a == 0x3000 || a == 0x200b)
        return true;
    if (in(kNoStart, b) || in(kNoEnd, a) || !isGraphemeBreak(s, at))
        return false;
    if (a == '-' || a == 0x2010 || a == 0x2013 || a == 0x2014)
        return wordClass(b) == Word::Letter && at >= 2 && wordClass(s[i - 2]) == Word::Letter;
    return isWide(a) || isWide(b);
}

bool hasRtl(const char32_t* s, std::size_t n)
{
    for (std::size_t i = 0; i < n; i++)
    {
        const char32_t c = static_cast<char32_t>(s[i]);
        if (c >= 0x590 && ((c < 0x900) || c == 0x200f || c == 0x202b || c == 0x202e || c == 0x2067 || (c >= 0xfb1d && c < 0xfe00) || (c >= 0xfe70 && c < 0xff00)
                           || (c >= 0x10800 && c < 0x11000) || (c >= 0x1e800 && c < 0x1f000)))
            return true;
    }
    return false;
}

void shape(const char32_t* s, int n, std::vector<char32_t>& out)
{
    out.assign(s, s + n);
    if (!hasRtl(s, static_cast<std::size_t>(n)))
        return;
    const auto at = [&](int i) { return out[static_cast<std::size_t>(i)]; };
    const auto transparent = [&](char32_t c) { return c >= 0x610 && c < 0x8ff && wordClass(c) == Word::Mark; };
    const auto joinsNext = [](char32_t c) { if (c == 0x640 || c == 0x200d) return true; const auto* f = arabic(c); return f && f[3]; };
    const auto joinsPrevious = [](char32_t c) { if (c == 0x640 || c == 0x200d) return true; const auto* f = arabic(c); return f && f[2]; };
    std::vector<char32_t> src(s, s + n);
    const auto near = [&](int i, int step) -> int {
        for (i += step; i >= 0 && i < n; i += step)
            if (!transparent(src[static_cast<std::size_t>(i)]))
                return i;
        return -1;
    };
    for (int i = 0; i < n; i++)
    {
        const char32_t c = src[static_cast<std::size_t>(i)];
        const auto* f = arabic(c);
        if (!f || at(i) == 0)
            continue;
        const int p = near(i, -1), q = near(i, 1);
        const bool before = p >= 0 && joinsNext(src[static_cast<std::size_t>(p)]) && f[2];
        if (c == 0x644 && q == i + 1) // lam + alef are one letter
        {
            bool done = false;
            for (const auto& l : kLamAlef)
                if (l[0] == src[static_cast<std::size_t>(q)])
                {
                    out[static_cast<std::size_t>(i)] = before ? l[2] : l[1];
                    out[static_cast<std::size_t>(q)] = 0;
                    done = true;
                }
            if (done)
            {
                i = q;
                continue;
            }
        }
        const bool next = q >= 0 && f[3] && joinsPrevious(src[static_cast<std::size_t>(q)]);
        const unsigned short g = before ? (next ? f[4] : f[2]) : (next ? f[3] : f[1]);
        if (g)
            out[static_cast<std::size_t>(i)] = g;
    }
}

char32_t mirrored(char32_t c)
{
    const SBCodepoint m = SBCodepointGetMirror(c);
    return m ? m : c;
}

void bidiLevels(const char32_t* s, int n, int direction, std::vector<unsigned char>& levels, int& base)
{
    const auto count = static_cast<std::size_t>(n);
    base = direction == 2 ? 1 : 0;
    levels.assign(count, static_cast<unsigned char>(base));
    if (n == 0)
        return;
    SBCodepointSequence seq = {SBStringEncodingUTF32, const_cast<char32_t*>(s), static_cast<SBUInteger>(n)};
    SBAlgorithmRef algorithm = SBAlgorithmCreate(&seq);
    if (!algorithm)
        return;
    const SBLevel want = direction == 1 ? 0 : direction == 2 ? 1 : SBLevelDefaultLTR;
    SBUInteger done = 0;
    bool first = true;
    while (done < static_cast<SBUInteger>(n)) // one paragraph, unless there are odd separators in it
    {
        SBParagraphRef p = SBAlgorithmCreateParagraph(algorithm, done, static_cast<SBUInteger>(n) - done, want);
        if (!p)
            break;
        const SBUInteger length = SBParagraphGetLength(p);
        const SBLevel* l = SBParagraphGetLevelsPtr(p);
        if (first)
            base = SBParagraphGetBaseLevel(p) & 1;
        first = false;
        for (SBUInteger i = 0; i < length; i++)
            levels[done + i] = l[i];
        SBParagraphRelease(p);
        if (length == 0)
            break;
        done += length;
    }
    SBAlgorithmRelease(algorithm);
    for (int i = n - 1; i >= 0; i--) // rule L1: tabs, and the spaces before them, go with the paragraph
        if (s[i] == '\t' || s[i] == 0x1f)
        {
            levels[static_cast<std::size_t>(i)] = static_cast<unsigned char>(base);
            while (i > 0 && (wordClass(s[i - 1]) == Word::Space || (s[i - 1] >= 0x2066 && s[i - 1] <= 0x2069)) && s[i - 1] != '\t')
                levels[static_cast<std::size_t>(--i)] = static_cast<unsigned char>(base);
        }
}

void visualOrder(const std::vector<unsigned char>& levels, int from, int to, int base, const char32_t* s, std::vector<int>& order)
{
    order.clear();
    if (to <= from)
        return;
    const int n = to - from;
    std::vector<unsigned char> l(levels.begin() + from, levels.begin() + to);
    for (int i = n - 1; i >= 0 && (s[from + i] == ' ' || s[from + i] == '\t' || s[from + i] == 0x3000); i--) // rule L1
        l[static_cast<std::size_t>(i)] = static_cast<unsigned char>(base);
    int high = 0;
    for (int i = 0; i < n; i++)
    {
        if (s[from + i] == '\t')
            l[static_cast<std::size_t>(i)] = static_cast<unsigned char>(base);
        order.push_back(from + i);
        high = std::max<int>(high, l[static_cast<std::size_t>(i)]);
    }
    for (int level = high; level > 0; level--) // rule L2. l is turned around too, to stay in step
        for (int i = 0; i < n;)
        {
            if (l[static_cast<std::size_t>(i)] < level)
            {
                i++;
                continue;
            }
            int j = i;
            while (j < n && l[static_cast<std::size_t>(j)] >= level)
                j++;
            std::reverse(order.begin() + i, order.begin() + j);
            std::reverse(l.begin() + i, l.begin() + j);
            i = j;
        }
}

Str visualText(const Str& s, int direction)
{
    if (direction != 2 && !hasRtl(s.data(), s.size()))
        return s;
    const int n = static_cast<int>(s.size());
    std::vector<char32_t> letters;
    std::vector<unsigned char> levels;
    std::vector<int> order;
    int base = 0;
    bidiLevels(s.data(), n, direction, levels, base);
    shape(s.data(), n, letters);
    visualOrder(levels, 0, n, base, s.data(), order);
    Str out;
    for (int i : order)
        if (const char32_t c = letters[static_cast<std::size_t>(i)])
            if (!(c >= 0x200b && c <= 0x200f) && !(c >= 0x202a && c <= 0x202e) && !(c >= 0x2060 && c <= 0x2069))
                out += levels[static_cast<std::size_t>(i)] & 1 ? mirrored(c) : c;
    return out;
}

}
