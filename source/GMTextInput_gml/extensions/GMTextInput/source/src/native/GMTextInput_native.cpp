// The functions of spec.gmidl. They check what comes from GML and hand it to the core (src/core).
#include "GMTextInput_native.h"

#include "core/GMExtUtils.h"
#include "ti_core.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <optional>

using namespace gmtextinput;
using gm::wire::GMBuffer;
using gm::wire::GMFunction;

#define GMTEXTINPUT_VERSION "1.0.0"

#if defined(__EMSCRIPTEN__)
// The game's buffers live outside WebAssembly's memory: tools/web/bridge.js copies just the bytes named here
extern "C" void gmti_reading(const void* p, std::uint32_t bytes);
extern "C" void gmti_written(const void* p, std::uint32_t bytes);
#else
static void gmti_reading(const void*, std::uint32_t) {}
static void gmti_written(const void*, std::uint32_t) {}
#endif

namespace
{

// The core doesn't know the spec: its numbers must be the same
static_assert(static_cast<int>(gm_enums::TextInputError::Failed) == Failed && static_cast<int>(gm_enums::TextInputError::NotAllowed) == NotAllowed);
static_assert(static_cast<int>(gm_enums::TextInputEvent::Refused) == static_cast<int>(Event::Refused) && static_cast<int>(gm_enums::TextInputEvent::Submit) == static_cast<int>(Event::Submit));
static_assert(static_cast<int>(gm_enums::TextInputRefusal::Secret) == static_cast<int>(Refusal::Secret));
static_assert(static_cast<int>(gm_enums::TextInputOption::WordMoves) == WordMoves && static_cast<int>(gm_enums::TextInputOption::TabStop) == TabStop
              && static_cast<int>(gm_enums::TextInputOption::Autofill) == Autofill && WordMoves + 1 == OptionCount);
static_assert(static_cast<int>(gm_enums::TextInputFilter::Identifier) == static_cast<int>(FilterKind::Identifier));
static_assert(static_cast<int>(gm_enums::TextInputKeyboard::Ascii) == static_cast<int>(KeyboardKind::Ascii));
static_assert(static_cast<int>(gm_enums::TextInputReturnKey::Send) == static_cast<int>(ReturnKind::Send));
static_assert(static_cast<int>(gm_enums::TextInputCapitals::All) == static_cast<int>(CapitalsKind::All));
static_assert(static_cast<int>(gm_enums::TextInputCommand::Previous) == static_cast<int>(Cmd::Previous) && static_cast<int>(Cmd::Previous) + 1 == static_cast<int>(Cmd::Count)
              && static_cast<int>(gm_enums::TextInputCommand::DeleteBack) == static_cast<int>(Cmd::DeleteBack) && static_cast<int>(gm_enums::TextInputCommand::Undo) == static_cast<int>(Cmd::Undo));
static_assert(static_cast<int>(gm_enums::TextInputClause::Target) == static_cast<int>(ClauseStyle::Target));

// GML's numbers: anything outside an int, or no number at all, becomes a place at the end or the start
int placeOf(double v) { return v >= 0 ? static_cast<int>(std::min(v, 2000000000.0)) : 0; }

Str textOf(std::string_view s) { return fromUtf8(s.data(), s.size()); }

// The text goes to GML; a password's copy in between is overwritten
std::string out(Str s)
{
    std::string r = toUtf8(s);
    wipe(s);
    return r;
}

unsigned char* bytesAt(const GMBuffer& b, double offset, std::size_t need)
{
    const auto size = static_cast<double>(b.length());
    if (!b.data() || !(offset >= 0) || offset + static_cast<double>(need) > size)
        return nullptr;
    return static_cast<unsigned char*>(static_cast<void*>(b.data())) + static_cast<std::size_t>(offset);
}

} // namespace

// =====================================================================================================================
// General
// =====================================================================================================================

std::string text_input_get_version() { return GMTEXTINPUT_VERSION; }
bool text_input_is_ready() { return true; }

std::optional<gm_structs::TextInputInfo> text_input_get_info()
{
    platform::Info i;
    platform::info(i);
    gm_structs::TextInputInfo o;
    o.backend = i.backend;
    o.method = i.method;
    o.composes = i.composes;
    o.virtual_keyboard = i.virtualKeyboard;
    o.blocks_keys = i.blocksKeys;
    o.emoji_picker = i.emojiPicker;
    o.autofill = i.autofill;
    return o;
}

void text_input_shutdown() { destroyAll(); }

// =====================================================================================================================
// Fields
// =====================================================================================================================

std::int32_t text_input_create(const std::optional<GMFunction>& callback)
{
    if (!callback)
        return createField(nullptr);
    // the field's number is only known when it exists; nothing is sent before
    auto id = std::make_shared<int>(0);
    *id = createField([f = *callback, id](Event e, double detail) { f.call(static_cast<double>(e), static_cast<double>(*id), detail); });
    return *id;
}

std::int32_t text_input_destroy(std::int32_t field) { return destroyField(field); }
bool text_input_exists(std::int32_t field) { return fieldExists(field); }
std::int32_t text_input_set_option(std::int32_t field, std::int32_t option, double value) { return setOption(field, option, value); }
double text_input_get_option(std::int32_t field, std::int32_t option) { return getOption(field, option); }
std::int32_t text_input_set_allowed(std::int32_t field, std::string_view allowed, std::string_view blocked) { return setAllowed(field, textOf(allowed), textOf(blocked)); }

std::int32_t text_input_set_mask(std::int32_t field, std::string_view letter)
{
    const Str s = textOf(letter);
    return s.empty() ? static_cast<std::int32_t>(InvalidArgument) : setMask(field, s[0]);
}

std::int32_t text_input_set_text(std::int32_t field, std::string_view text, bool keep_undo)
{
    Str s = textOf(text);
    const int r = setText(field, s, keep_undo);
    wipe(s);
    return r;
}

std::string text_input_get_text(std::int32_t field) { return out(getText(field)); }
std::string text_input_get_text_part(std::int32_t field, double from, double to) { return out(getText(field, placeOf(from), placeOf(to))); }
std::string text_input_get_selected_text(std::int32_t field)
{
    const int a = static_cast<int>(query(field, QAnchor)), b = static_cast<int>(query(field, QCaret));
    return a < 0 || a == b ? std::string() : out(getText(field, std::min(a, b), std::max(a, b)));
}
double text_input_get_length(std::int32_t field) { return query(field, QLength); }
std::int32_t text_input_insert(std::int32_t field, std::string_view text) { return insertText(field, textOf(text)); }

// =====================================================================================================================
// Caret, selection, commands
// =====================================================================================================================

std::int32_t text_input_set_selection(std::int32_t field, double anchor, double caret) { return select(field, placeOf(anchor), placeOf(caret)); }
double text_input_get_caret(std::int32_t field) { return query(field, QCaret); }
double text_input_get_anchor(std::int32_t field) { return query(field, QAnchor); }
std::int32_t text_input_command(std::int32_t field, std::int32_t command, bool extend) { return gmtextinput::command(field, command, extend); }
bool text_input_can_undo(std::int32_t field) { return query(field, QCanUndo) > 0; }
bool text_input_can_redo(std::int32_t field) { return query(field, QCanRedo) > 0; }
std::int32_t text_input_clear_undo(std::int32_t field) { return clearUndo(field); }

// =====================================================================================================================
// Composition
// =====================================================================================================================

std::optional<gm_structs::TextInputComposition> text_input_get_composition(std::int32_t field)
{
    if (!(query(field, QComposing) > 0))
        return std::nullopt;
    gm_structs::TextInputComposition o;
    o.start = query(field, QCompStart);
    o.length = query(field, QCompLength);
    o.caret = query(field, QCompCaret);
    o.clauses = static_cast<double>(getClauses(field).size());
    o.text = out(getText(field, static_cast<int>(o.start), static_cast<int>(o.start + o.length)));
    return o;
}

std::optional<gm_structs::TextInputClauseInfo> text_input_get_clause(std::int32_t field, std::int32_t index)
{
    const std::vector<Clause> all = getClauses(field);
    if (index < 0 || static_cast<std::size_t>(index) >= all.size())
        return std::nullopt;
    const Clause& c = all[static_cast<std::size_t>(index)];
    gm_structs::TextInputClauseInfo o;
    o.start = c.start;
    o.length = c.length;
    o.style = static_cast<double>(c.style);
    return o;
}

std::int32_t text_input_finish_composition(std::int32_t field, bool keep) { return finishComposition(field, keep); }

// =====================================================================================================================
// Focus and the keyboard on the screen
// =====================================================================================================================

std::int32_t text_input_focus(std::int32_t field) { return focusField(field); }
std::int32_t text_input_blur() { return blurField(); }
std::int32_t text_input_get_focus() { return focusedField(); }

std::int32_t text_input_on_keyboard(const std::optional<GMFunction>& callback)
{
    if (callback)
        onKeyboard([f = *callback](bool visible, double height) { f.call(visible, height); });
    else
        onKeyboard(nullptr);
    return Ok;
}

std::int32_t text_input_keyboard_show(bool show) { return hasFocus() ? platform::showKeyboard(show) : static_cast<int>(NotFocused); }

bool text_input_keyboard_is_visible()
{
    bool visible = false;
    double height = 0;
    keyboardState(visible, height);
    return visible;
}

double text_input_keyboard_get_height()
{
    bool visible = false;
    double height = 0;
    keyboardState(visible, height);
    return visible ? height : 0;
}

std::int32_t text_input_show_emoji_picker() { return hasFocus() ? platform::emojiPicker() : static_cast<int>(NotFocused); }

// =====================================================================================================================
// Layout
// =====================================================================================================================

std::int32_t text_input_font_create(double line_height, bool kerning) { return createFont(line_height, kerning); }
std::int32_t text_input_font_set_line_height(std::int32_t font, double line_height) { return setFontLine(font, line_height); }

std::int32_t text_input_font_set_widths(std::int32_t font, GMBuffer buffer, double offset, std::int32_t count)
{
    if (count < 0 || count > 1000000)
        return InvalidArgument;
    const std::size_t bytes = static_cast<std::size_t>(count) * 12;
    const unsigned char* p = bytesAt(buffer, offset, bytes);
    if (!p)
        return InvalidArgument;
    if (bytes)
        gmti_reading(p, static_cast<std::uint32_t>(bytes));
    std::vector<float> records(static_cast<std::size_t>(count) * 3);
    if (bytes)
        std::memcpy(records.data(), p, bytes); // the offset can be anything
    return setGlyphs(font, records.data(), count);
}

std::int32_t text_input_set_font(std::int32_t field, std::int32_t font) { return setFieldFont(field, font); }
std::string text_input_get_missing(std::int32_t field) { return missingGlyphs(field); }
std::int32_t text_input_set_size(std::int32_t field, double width, double height) { return setSize(field, width, height); }
std::int32_t text_input_set_place(std::int32_t field, double x, double y, double scale_x, double scale_y, double window_width, double window_height)
{
    return place(field, x, y, scale_x, scale_y, window_width, window_height);
}
std::int32_t text_input_scroll_to(std::int32_t field, double x, double y) { return scrollTo(field, x, y); }
double text_input_get_scroll_x(std::int32_t field) { return query(field, QScrollX); }
double text_input_get_scroll_y(std::int32_t field) { return query(field, QScrollY); }
double text_input_get_content_width(std::int32_t field) { return query(field, QContentW); }
double text_input_get_content_height(std::int32_t field) { return query(field, QContentH); }
double text_input_get_line_count(std::int32_t field) { return query(field, QLines); }

std::optional<gm_structs::TextInputRect> text_input_get_rect(std::int32_t field, double index)
{
    Rect r;
    if (!rectAt(field, placeOf(index), r))
        return std::nullopt;
    gm_structs::TextInputRect o;
    o.x = r.x;
    o.y = r.y;
    o.w = r.w;
    o.h = r.h;
    return o;
}

double text_input_index_at(std::int32_t field, double x, double y) { return indexAt(field, x, y); }
std::int32_t text_input_pointer(std::int32_t field, std::int32_t phase, double x, double y, bool extend) { return pointer(field, phase, x, y, extend); }
double text_input_get_revision(std::int32_t field) { return query(field, QRevision); }

double text_input_get_view(std::int32_t field, GMBuffer buffer, double offset)
{
    if (!fieldExists(field))
        return InvalidField;
    unsigned char* p = bytesAt(buffer, offset, 0);
    if (!p)
        return InvalidArgument;
    const std::size_t room = static_cast<std::size_t>(static_cast<double>(buffer.length()) - offset), n = writeView(field, p, room);
    if (n && n <= room)
        gmti_written(p, static_cast<std::uint32_t>(n));
    return static_cast<double>(n);
}

std::string text_input_get_visual(std::string_view text, std::int32_t direction) { return toUtf8(visualText(textOf(text), direction)); }

// =====================================================================================================================
// Tests
// =====================================================================================================================

std::int32_t text_input_simulate_text(std::string_view text) { return hasFocus() ? platform::simulateText(textOf(text)) : static_cast<int>(NotFocused); }

std::int32_t text_input_simulate_composition(std::string_view text, double caret, double target_start, double target_length, bool commit)
{
    if (!hasFocus())
        return NotFocused;
    const Str s = textOf(text);
    const int n = static_cast<int>(s.size()), a = std::min(placeOf(target_start), n), b = a + std::min(placeOf(target_length), n - a);
    std::vector<Clause> clauses;
    if (b > a)
    {
        if (a > 0)
            clauses.push_back({0, a, ClauseStyle::Converted});
        clauses.push_back({a, b - a, ClauseStyle::Target});
        if (b < n)
            clauses.push_back({b, n - b, ClauseStyle::Converted});
    }
    else if (n)
        clauses.push_back({0, n, ClauseStyle::Typed});
    return platform::simulateCompose(s, std::min(placeOf(caret), n), clauses, commit);
}

std::int32_t text_input_simulate_key(std::int32_t key, std::int32_t modifiers)
{
    if (key <= 0 || key > 255)
        return InvalidArgument;
    return hasFocus() ? platform::simulateKey(key, modifiers) : static_cast<int>(NotFocused);
}
