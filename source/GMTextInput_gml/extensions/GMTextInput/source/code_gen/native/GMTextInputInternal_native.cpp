// ##### extgen :: Auto-generated file do not edit!! #####

#include "GMTextInputInternal_native.h"
#include "GMTextInputInternal_exports.h"

using namespace gm_structs;
using namespace gm::wire::codec;

static gm::runtime::DispatchQueue __dispatch_queue;

// Internal function used for fetching dispatched function calls to GML
GMEXPORT double __EXT_NATIVE__GMTextInput_invocation_handler(char* __ret_buffer, double __ret_buffer_length)
{
    gm::byteio::BufferWriter __bw{ __ret_buffer, static_cast<size_t>(__ret_buffer_length) };
    return __dispatch_queue.fetch(__bw);
}

static std::queue<gm::wire::GMBuffer> __buffer_queue;

// Internal function used for queueing buffers to native code
GMEXPORT double __EXT_NATIVE__GMTextInput_queue_buffer(char* __arg_buffer, double __arg_buffer_length)
{
    gm::wire::GMBuffer __buff{__arg_buffer, static_cast<uint64_t>(__arg_buffer_length)};
    __buffer_queue.push(__buff);

    return 1.0;
}

GMEXPORT char* __EXT_NATIVE__text_input_get_version()
{
    static std::string __result;
    __result = text_input_get_version();
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__text_input_is_ready()
{
    auto&& __result = text_input_is_ready();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_get_info(char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = text_input_get_info();
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: optional<struct TextInputInfo>
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__text_input_shutdown()
{
    text_input_shutdown();
    return 0;
}

GMEXPORT double __EXT_NATIVE__text_input_create(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: callback, type: optional<Function>
    std::optional<gm::wire::GMFunction> callback = std::nullopt;
    if (gm::wire::codec::readValue<bool>(__br))
    {
        callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);
    }

    auto&& __result = text_input_create(callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_destroy(double field)
{
    auto&& __result = text_input_destroy(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_exists(double field)
{
    auto&& __result = text_input_exists(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_set_option(double field, double option, double value)
{
    auto&& __result = text_input_set_option(static_cast<std::int32_t>(field), static_cast<std::int32_t>(option), static_cast<double>(value));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_get_option(double field, double option)
{
    auto&& __result = text_input_get_option(static_cast<std::int32_t>(field), static_cast<std::int32_t>(option));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_set_allowed(double field, char* allowed, char* blocked)
{
    auto&& __result = text_input_set_allowed(static_cast<std::int32_t>(field), allowed, blocked);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_set_mask(double field, char* letter)
{
    auto&& __result = text_input_set_mask(static_cast<std::int32_t>(field), letter);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_set_text(double field, char* text, double keep_undo)
{
    auto&& __result = text_input_set_text(static_cast<std::int32_t>(field), text, static_cast<bool>(keep_undo));
    return static_cast<double>(__result);
}

GMEXPORT char* __EXT_NATIVE__text_input_get_text(double field)
{
    static std::string __result;
    __result = text_input_get_text(static_cast<std::int32_t>(field));
    return (char*)__result.c_str();
}

GMEXPORT char* __EXT_NATIVE__text_input_get_text_part(double field, double from, double to)
{
    static std::string __result;
    __result = text_input_get_text_part(static_cast<std::int32_t>(field), static_cast<double>(from), static_cast<double>(to));
    return (char*)__result.c_str();
}

GMEXPORT char* __EXT_NATIVE__text_input_get_selected_text(double field)
{
    static std::string __result;
    __result = text_input_get_selected_text(static_cast<std::int32_t>(field));
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__text_input_get_length(double field)
{
    auto&& __result = text_input_get_length(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_insert(double field, char* text)
{
    auto&& __result = text_input_insert(static_cast<std::int32_t>(field), text);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_set_selection(double field, double anchor, double caret)
{
    auto&& __result = text_input_set_selection(static_cast<std::int32_t>(field), static_cast<double>(anchor), static_cast<double>(caret));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_get_caret(double field)
{
    auto&& __result = text_input_get_caret(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_get_anchor(double field)
{
    auto&& __result = text_input_get_anchor(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_command(double field, double command, double extend)
{
    auto&& __result = text_input_command(static_cast<std::int32_t>(field), static_cast<std::int32_t>(command), static_cast<bool>(extend));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_can_undo(double field)
{
    auto&& __result = text_input_can_undo(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_can_redo(double field)
{
    auto&& __result = text_input_can_redo(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_clear_undo(double field)
{
    auto&& __result = text_input_clear_undo(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_get_composition(double field, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = text_input_get_composition(static_cast<std::int32_t>(field));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: optional<struct TextInputComposition>
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__text_input_get_clause(double field, double index, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = text_input_get_clause(static_cast<std::int32_t>(field), static_cast<std::int32_t>(index));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: optional<struct TextInputClauseInfo>
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__text_input_finish_composition(double field, double keep)
{
    auto&& __result = text_input_finish_composition(static_cast<std::int32_t>(field), static_cast<bool>(keep));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_focus(double field)
{
    auto&& __result = text_input_focus(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_blur()
{
    auto&& __result = text_input_blur();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_get_focus()
{
    auto&& __result = text_input_get_focus();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_on_keyboard(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: callback, type: optional<Function>
    std::optional<gm::wire::GMFunction> callback = std::nullopt;
    if (gm::wire::codec::readValue<bool>(__br))
    {
        callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);
    }

    auto&& __result = text_input_on_keyboard(callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_keyboard_show(double show)
{
    auto&& __result = text_input_keyboard_show(static_cast<bool>(show));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_keyboard_is_visible()
{
    auto&& __result = text_input_keyboard_is_visible();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_keyboard_get_height()
{
    auto&& __result = text_input_keyboard_get_height();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_show_emoji_picker()
{
    auto&& __result = text_input_show_emoji_picker();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_font_create(double line_height, double kerning)
{
    auto&& __result = text_input_font_create(static_cast<double>(line_height), static_cast<bool>(kerning));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_font_set_line_height(double font, double line_height)
{
    auto&& __result = text_input_font_set_line_height(static_cast<std::int32_t>(font), static_cast<double>(line_height));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_font_set_widths(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: font, type: Int32
    std::int32_t font = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Float64
    double offset = gm::wire::codec::readValue<double>(__br);

    // field: count, type: Int32
    std::int32_t count = gm::wire::codec::readValue<std::int32_t>(__br);

    auto&& __result = text_input_font_set_widths(font, buffer, offset, count);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_set_font(double field, double font)
{
    auto&& __result = text_input_set_font(static_cast<std::int32_t>(field), static_cast<std::int32_t>(font));
    return static_cast<double>(__result);
}

GMEXPORT char* __EXT_NATIVE__text_input_get_missing(double field)
{
    static std::string __result;
    __result = text_input_get_missing(static_cast<std::int32_t>(field));
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__text_input_set_size(double field, double width, double height)
{
    auto&& __result = text_input_set_size(static_cast<std::int32_t>(field), static_cast<double>(width), static_cast<double>(height));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_set_place(double field, double x, double y, double scale_x, double scale_y, double window_width, double window_height)
{
    auto&& __result = text_input_set_place(static_cast<std::int32_t>(field), static_cast<double>(x), static_cast<double>(y), static_cast<double>(scale_x), static_cast<double>(scale_y), static_cast<double>(window_width), static_cast<double>(window_height));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_scroll_to(double field, double x, double y)
{
    auto&& __result = text_input_scroll_to(static_cast<std::int32_t>(field), static_cast<double>(x), static_cast<double>(y));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_get_scroll_x(double field)
{
    auto&& __result = text_input_get_scroll_x(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_get_scroll_y(double field)
{
    auto&& __result = text_input_get_scroll_y(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_get_content_width(double field)
{
    auto&& __result = text_input_get_content_width(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_get_content_height(double field)
{
    auto&& __result = text_input_get_content_height(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_get_line_count(double field)
{
    auto&& __result = text_input_get_line_count(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_get_rect(double field, double index, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = text_input_get_rect(static_cast<std::int32_t>(field), static_cast<double>(index));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: optional<struct TextInputRect>
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__text_input_index_at(double field, double x, double y)
{
    auto&& __result = text_input_index_at(static_cast<std::int32_t>(field), static_cast<double>(x), static_cast<double>(y));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_pointer(double field, double phase, double x, double y, double extend)
{
    auto&& __result = text_input_pointer(static_cast<std::int32_t>(field), static_cast<std::int32_t>(phase), static_cast<double>(x), static_cast<double>(y), static_cast<bool>(extend));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_get_revision(double field)
{
    auto&& __result = text_input_get_revision(static_cast<std::int32_t>(field));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_get_view(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: field, type: Int32
    std::int32_t field = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Float64
    double offset = gm::wire::codec::readValue<double>(__br);

    auto&& __result = text_input_get_view(field, buffer, offset);
    return static_cast<double>(__result);
}

GMEXPORT char* __EXT_NATIVE__text_input_get_visual(char* text, double direction)
{
    static std::string __result;
    __result = text_input_get_visual(text, static_cast<std::int32_t>(direction));
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__text_input_simulate_text(char* text)
{
    auto&& __result = text_input_simulate_text(text);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_simulate_composition(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: text, type: String
    std::string_view text = gm::wire::codec::readValue<std::string_view>(__br);

    // field: caret, type: Float64
    double caret = gm::wire::codec::readValue<double>(__br);

    // field: target_start, type: Float64
    double target_start = gm::wire::codec::readValue<double>(__br);

    // field: target_length, type: Float64
    double target_length = gm::wire::codec::readValue<double>(__br);

    // field: commit, type: Bool
    bool commit = gm::wire::codec::readValue<bool>(__br);

    auto&& __result = text_input_simulate_composition(text, caret, target_start, target_length, commit);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__text_input_simulate_key(double key, double modifiers)
{
    auto&& __result = text_input_simulate_key(static_cast<std::int32_t>(key), static_cast<std::int32_t>(modifiers));
    return static_cast<double>(__result);
}

