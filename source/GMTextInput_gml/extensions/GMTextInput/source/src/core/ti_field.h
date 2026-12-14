// Inside the core: ti_field.cpp (editing), ti_calls.cpp (who asks for it) and ti_layout.cpp (where letters are) share this.
#pragma once
#include "ti_core.h"

#include <memory>

namespace gmtextinput
{

// Locks the core. When the outermost one ends, the platform and the game hear what happened, without the lock
struct Scope
{
    Field* f = nullptr;
    explicit Scope(int id, bool fromPlatform = false); // -1: the focused field
    ~Scope();
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
    explicit operator bool() const { return f != nullptr; }
};

extern std::map<int, std::unique_ptr<Field>> g_fields;
extern std::map<int, Font> g_fonts;

inline std::size_t at(int i) { return static_cast<std::size_t>(i); }

Field* findField(int id);
int focusId();
bool fromPlatform();
void mark(Field& f, unsigned dirty);
void emit(Field& f, Event e, double detail = 0);
void later(std::function<void()> action);

// Layout
void update(Field& f); // the lines, when they are stale
int lineOf(const Field& f, int index, bool after);
double xInLine(const Field& f, int line, int index, bool after);
int indexInLine(const Field& f, int line, double x, bool* after = nullptr);
bool rtlAt(const Field& f, int index);
double lineHeight(const Field& f);
Rect rectOf(Field& f, int from, int to);

// Editing
void change(Field& f, int from, int to, const Str& s, int kind);          // with undo
void put(Field& f, int from, int to, const Str& s);                        // without
Str clean(Field& f, const Str& s, int from, int to, bool limits);          // what filters and limits leave of s
void insertClean(Field& f, const Str& s, int from, int to, int kind);
bool writable(Field& f);
void moveCaret(Field& f, int to, bool extend, bool after);
void stopComposition(Field& f, bool keep);
void clearComposition(Field& f);
void forget(std::vector<Edit>& edits);
int wordStart(const Field& f, int i);
int wordEnd(const Field& f, int i);
void doCommand(Field& f, Cmd cmd, bool extend);
void setFocus(int id, bool all);
void destroyNow(int id);

}
