// GMTextInput's editing core: the same on every platform. A field holds its text as code points (as GameMaker counts them),
// the caret and selection, the text an input method is still composing, undo, and where every letter is drawn.
//
// The platform files (src/platform) bring in keys, composed text and the keyboard's height, and are told what changed.
// Nothing here is ever written to a log: a field may hold a password.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace gmtextinput
{

using u32 = std::uint32_t;
using u64 = std::uint64_t;
using Str = std::u32string;

// ---------------------------------------------------------------------------------------------------------------------
// The numbers of spec.gmidl's enums (GMTextInput_native.cpp checks that they are the same)
// ---------------------------------------------------------------------------------------------------------------------
enum Error { Ok = 0, InvalidField = -1, InvalidArgument = -2, NotSupported = -3, NotFocused = -4, NotAllowed = -5, Failed = -6 };

enum class Event { Focus = 0, Blur, Change, Selection, Composition, Submit, Cancel, Next, Previous, Above, Below, Refused, Keyboard };

enum class Refusal { TooLong = 1, Filtered = 2, ReadOnly = 3, Secret = 4 };

enum Option
{
    Multiline, Password, ReadOnly, MaxLength, MaxBytes, Filter, Keyboard, ReturnKey, Capitals, Autocorrect, Autofill, NoLearning,
    EnterSubmits, BlurOnSubmit, TabStop, AcceptTab, Wrap, Align, Direction, TabWidth, UndoLimit, WordMoves, OptionCount
};
enum class FilterKind { None, Digits, Integer, Decimal, Letters, Alphanumeric, Ascii, Identifier };
enum class KeyboardKind { Text, Email, Url, Number, Decimal, Phone, Search, Ascii };
enum class ReturnKind { Default, Done, Go, Next, Search, Send };
enum class CapitalsKind { None, Words, Sentences, All };

enum class Cmd
{
    Left, Right, WordLeft, WordRight, LineStart, LineEnd, Up, Down, PageUp, PageDown, Start, End,
    SelectAll, SelectWord, SelectLine, SelectNone,
    DeleteBack, DeleteForward, DeleteWordBack, DeleteWordForward, DeleteToLineStart, DeleteToLineEnd, DeleteSelection,
    Undo, Redo, Copy, Cut, Paste, NewLine, Tab, Submit, Cancel, Next, Previous, Count
};

// How an input method wants a part of its text marked
enum class ClauseStyle { Typed = 0, Converted = 1, Target = 2 };
struct Clause
{
    int start = 0, length = 0; // inside the composition
    ClauseStyle style = ClauseStyle::Typed;
};

// ---------------------------------------------------------------------------------------------------------------------
// Unicode
// ---------------------------------------------------------------------------------------------------------------------
Str fromUtf8(const char* s, std::size_t n);
inline Str fromUtf8(const std::string& s) { return fromUtf8(s.data(), s.size()); }
std::string toUtf8(const char32_t* s, std::size_t n);
inline std::string toUtf8(const Str& s) { return toUtf8(s.data(), s.size()); }
Str fromUtf16(const char16_t* s, std::size_t n);
std::u16string toUtf16(const Str& s);
int toUtf16Index(const Str& s, int index);   // code points -> UTF-16 units
int fromUtf16Index(const Str& s, int index); // and back; inside a pair: the pair's start
int utf8Length(char32_t c);
// Overwrites the memory, so that a password doesn't stay in it
void wipe(Str& s);

enum class Word { Punctuation, Space, Letter, Han, Hiragana, Katakana, Mark };
Word wordClass(char32_t c);
bool isWide(char32_t c);
bool isPictograph(char32_t c);
bool isGraphemeBreak(const Str& s, int i);
int nextGrapheme(const Str& s, int i);
int prevGrapheme(const Str& s, int i);
bool canBreakLine(const Str& s, int i); // a line may end before s[i]
bool hasRtl(const char32_t* s, std::size_t n);
// One paragraph's letters as they are drawn: Arabic joined, 0 = drawn as part of the letter before
void shape(const char32_t* s, int n, std::vector<char32_t>& out);
// Levels of a paragraph (odd = right to left). direction: 0 by its first strong letter, 1 left to right, 2 right to left
void bidiLevels(const char32_t* s, int n, int direction, std::vector<unsigned char>& levels, int& base);
// A line of text as a plain drawing function needs it: joined, mirrored and from left to right
Str visualText(const Str& s, int direction);
void visualOrder(const std::vector<unsigned char>& levels, int from, int to, int base, const char32_t* s, std::vector<int>& order);
char32_t mirrored(char32_t c);

// ---------------------------------------------------------------------------------------------------------------------
// Fonts: GameMaker measures, the core adds up
// ---------------------------------------------------------------------------------------------------------------------

// Asked for every letter of a text at every change: a plain table, and a map for what lies behind the first 65536
struct Widths
{
    static constexpr float kUnknown = -2000000;
    float get(char32_t c) const
    {
        if (c < flat.size())
            return flat[c];
        const auto i = others.find(c);
        return i == others.end() ? kUnknown : i->second;
    }
    void set(char32_t c, float w)
    {
        if (c >= 0x10000)
            others[c] = w;
        else
        {
            if (c >= flat.size())
                flat.resize((c | 0x3ff) + 1, kUnknown);
            flat[c] = w;
        }
    }

private:
    std::vector<float> flat;
    std::unordered_map<char32_t, float> others;
};

struct Font
{
    Widths advance; // < 0: the font doesn't have it
    std::unordered_map<u64, float> kerning;
    double line = 20;
    bool pairs = false;
};

// ---------------------------------------------------------------------------------------------------------------------
// A field
// ---------------------------------------------------------------------------------------------------------------------
struct Rect
{
    double x = 0, y = 0, w = 0, h = 0;
};

struct Line
{
    int start = 0, end = 0, next = 0; // [start, end) is drawn; the next line starts at `next`
    int para = 0;
    double width = 0;
};
struct Paragraph
{
    int start = 0, end = 0, base = 0; // base level
    bool plain = true;                // left to right only
};

struct Edit
{
    int pos = 0;
    Str removed, inserted;
    int anchor0 = 0, caret0 = 0, anchor1 = 0, caret1 = 0;
    int kind = 0; // 1 typed, 2 deleted backwards, 3 deleted forwards, 0 anything else
    double time = 0;
};

struct Field
{
    int id = 0;
    std::function<void(Event, double)> callback;
    double option[OptionCount] = {};
    Str allowed, blocked;
    char32_t mask = 0x2022;

    Str text;
    int anchor = 0, caret = 0;
    bool after = false; // the caret belongs to the letter before it (end of a wrapped line, changes of direction)
    double goal = -1;   // x that up and down try to keep

    bool composing = false;
    int compStart = 0, compLength = 0;
    std::vector<Clause> clauses;
    Str compReplaced; // what the composition took the place of, for undo and cancel
    int compAnchor = 0, compCaret = 0;

    std::vector<Edit> undo, redo;

    // layout
    int font = 0;
    double width = 200, height = 24;
    double scrollX = 0, scrollY = 0;
    bool stale = true, follow = true;
    std::vector<Line> lines;
    std::vector<Paragraph> paras;
    std::vector<char32_t> shown;       // what is drawn for each letter
    std::vector<float> advance;        // its width
    std::vector<unsigned char> levels; // empty: all left to right
    std::unordered_set<u64> missing;   // letters (and pairs) without a width yet
    double contentW = 0;

    // where it is in the window, in window pixels
    double placeX = 0, placeY = 0, scaleX = 1, scaleY = 1, windowW = 0, windowH = 0;
    double placedTime = -1e9; // a field that isn't drawn any more can't be touched

    // pointer
    int clicks = 0, unit = 0, unitStart = 0, unitEnd = 0;
    double clickX = 0, clickY = 0, clickTime = -1e9;
    bool dragging = false;

    u32 revision = 1;
    unsigned dirty = 0;

    bool on(Option o) const { return option[o] != 0; }
    int opt(Option o) const { return static_cast<int>(option[o]); }
    int size() const { return static_cast<int>(text.size()); }
    int selStart() const { return anchor < caret ? anchor : caret; }
    int selEnd() const { return anchor < caret ? caret : anchor; }
};

enum Dirty : unsigned { kText = 1, kSelection = 2, kComposition = 4, kView = 8, kOptions = 16, kForce = 32 };

// What a platform needs to know of the focused field
struct Snapshot
{
    int id = 0;
    Str text;
    int anchor = 0, caret = 0;
    bool composing = false;
    int compStart = 0, compLength = 0;
    int option[OptionCount] = {};
    Rect place;            // in window pixels
    double windowW = 0, windowH = 0;
};

// ---------------------------------------------------------------------------------------------------------------------
// Calls from GML (any thread; every one locks)
// ---------------------------------------------------------------------------------------------------------------------
int createField(std::function<void(Event, double)> callback);
int destroyField(int id);
bool fieldExists(int id);
void destroyAll();

int setOption(int id, int option, double value);
double getOption(int id, int option);
int setAllowed(int id, const Str& allowed, const Str& blocked);
int setMask(int id, char32_t mask);

int setText(int id, const Str& text, bool keepUndo);
Str getText(int id, int from = 0, int to = -1);
int insertText(int id, const Str& text);
int select(int id, int anchor, int caret);
int command(int id, int cmd, bool extend);
int clearUndo(int id);
double query(int id, int what); // Query
enum Query { QLength, QCaret, QAnchor, QRevision, QCanUndo, QCanRedo, QComposing, QCompStart, QCompLength, QScrollX, QScrollY, QContentW, QContentH, QLines, QLineHeight, QBytes, QDirection, QCompCaret };
std::vector<Clause> getClauses(int id);

int focusField(int id);
int blurField();
int focusedField();
int finishComposition(int id, bool keep);

int createFont(double line, bool pairs);
int setFontLine(int font, double line);
int setGlyphs(int font, const float* records, int count); // first, second (or 0), width
int setFieldFont(int id, int font);
std::string missingGlyphs(int id); // letters and pairs, as [a][b] couples: b = U+0001 for a letter alone
int setSize(int id, double w, double h);
int place(int id, double x, double y, double sx, double sy, double windowW, double windowH);
int scrollTo(int id, double x, double y);
bool rectAt(int id, int index, Rect& out);
int indexAt(int id, double x, double y);
enum class Pointer { Press, Drag, Release };
int pointer(int id, int phase, double x, double y, bool extend);
// Everything that is needed to draw the field. Returns the bytes it takes; writes only when they fit
std::size_t writeView(int id, unsigned char* out, std::size_t size);

// ---------------------------------------------------------------------------------------------------------------------
// Calls from the platforms, about the focused field
// ---------------------------------------------------------------------------------------------------------------------
bool snapshot(Snapshot& out);
void typed(const Str& text);                              // finished text, from a key or an input method
void typedOver(const Str& text, int from, int to);        // ... in place of a part of the text
void compose(const Str& text, int caret, const std::vector<Clause>& clauses);
void composeOver(const Str& text, int caret, int from, int to);
void composeEnd(bool keep);                               // keep: what is there becomes normal text
void setComposingRange(int from, int to);                 // normal text becomes a composition
void hardCommand(Cmd cmd, bool extend);
void hardSelect(int anchor, int caret);
// The platform has an editor of its own (Android, browsers) and tells how it is now. strict: the length limit also holds for
// text that is still composed
void mirror(const Str& text, int anchor, int caret, int compStart, int compEnd, bool strict);
void keyboardChanged(bool visible, double height);        // window pixels
void focusLost();                                         // the window or the system took it away
Rect windowRect(int from, int to);                        // of the first line of that part, in window pixels
int windowIndex(double x, double y);
bool hasFocus();
// focus a field the player touched, before GML knows (browsers open their keyboard only during the touch)
int fieldAtWindow(double x, double y);

// The keyboard, for all fields
void onKeyboard(std::function<void(bool, double)> callback);
void keyboardState(bool& visible, double& height);

double now(); // seconds

// ---------------------------------------------------------------------------------------------------------------------
// What every platform file implements. Called without the lock
// ---------------------------------------------------------------------------------------------------------------------
namespace platform
{
struct Info
{
    std::string backend, method; // "imm32"; "Microsoft IME" or what is known of it
    bool composes = false, virtualKeyboard = false, blocksKeys = false, emojiPicker = false, autofill = false;
};
int focus(const Snapshot& s);          // also when the field that had it was another one
void blur();
void changed(const Snapshot& s, unsigned dirty); // by the game or a key the core handled, not by the platform itself
void moved();                          // the caret is somewhere else: move the candidates
void cancelComposition(bool keep);     // the input method must forget what it has
int copy(const Str& text);
int paste();                           // answers with typed(), now or later
int showKeyboard(bool show);
int emojiPicker();
void info(Info& out);
// Tests: the same way in as the real thing, as far as the platform allows
int simulateText(const Str& text);
int simulateCompose(const Str& text, int caret, const std::vector<Clause>& clauses, bool commit);
int simulateKey(int key, int modifiers);
void shutdown();
}

}
