// ##### extgen :: Auto-generated file do not edit!! #####

#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
#include <array>
#include <optional>
#include "core/GMExtWire.h"

namespace gm_consts
{
}


namespace gm_enums
{
    enum class TextInputError : std::int32_t
    {
        Ok = 0,
        InvalidField = -1,
        InvalidArgument = -2,
        NotSupported = -3,
        NotFocused = -4,
        NotAllowed = -5,
        Failed = -6
    };

    enum class TextInputEvent : std::int32_t
    {
        Focus = 0,
        Blur = 1,
        Change = 2,
        Selection = 3,
        Composition = 4,
        Submit = 5,
        Cancel = 6,
        Next = 7,
        Previous = 8,
        Above = 9,
        Below = 10,
        Refused = 11
    };

    enum class TextInputRefusal : std::int32_t
    {
        TooLong = 1,
        Filtered = 2,
        ReadOnly = 3,
        Secret = 4
    };

    enum class TextInputOption : std::int32_t
    {
        Multiline = 0,
        Password = 1,
        ReadOnly = 2,
        MaxLength = 3,
        MaxBytes = 4,
        Filter = 5,
        Keyboard = 6,
        ReturnKey = 7,
        Capitals = 8,
        Autocorrect = 9,
        Autofill = 10,
        NoLearning = 11,
        EnterSubmits = 12,
        BlurOnSubmit = 13,
        TabStop = 14,
        AcceptTab = 15,
        Wrap = 16,
        Align = 17,
        Direction = 18,
        TabWidth = 19,
        UndoLimit = 20,
        WordMoves = 21
    };

    enum class TextInputFilter : std::int32_t
    {
        None = 0,
        Digits = 1,
        Integer = 2,
        Decimal = 3,
        Letters = 4,
        Alphanumeric = 5,
        Ascii = 6,
        Identifier = 7
    };

    enum class TextInputKeyboard : std::int32_t
    {
        Text = 0,
        Email = 1,
        Url = 2,
        Number = 3,
        Decimal = 4,
        Phone = 5,
        Search = 6,
        Ascii = 7
    };

    enum class TextInputReturnKey : std::int32_t
    {
        Default = 0,
        Done = 1,
        Go = 2,
        Next = 3,
        Search = 4,
        Send = 5
    };

    enum class TextInputCapitals : std::int32_t
    {
        None = 0,
        Words = 1,
        Sentences = 2,
        All = 3
    };

    enum class TextInputAutofill : std::int32_t
    {
        None = 0,
        Username = 1,
        Password = 2,
        NewPassword = 3,
        Email = 4,
        OneTimeCode = 5,
        Name = 6,
        GivenName = 7,
        FamilyName = 8,
        Phone = 9,
        Street = 10,
        City = 11,
        PostalCode = 12,
        Country = 13
    };

    enum class TextInputAlign : std::int32_t
    {
        Start = 0,
        Center = 1,
        Right = 2,
        Left = 3
    };

    enum class TextInputDirection : std::int32_t
    {
        Auto = 0,
        LeftToRight = 1,
        RightToLeft = 2
    };

    enum class TextInputCommand : std::int32_t
    {
        Left = 0,
        Right = 1,
        WordLeft = 2,
        WordRight = 3,
        LineStart = 4,
        LineEnd = 5,
        Up = 6,
        Down = 7,
        PageUp = 8,
        PageDown = 9,
        Start = 10,
        End = 11,
        SelectAll = 12,
        SelectWord = 13,
        SelectLine = 14,
        SelectNone = 15,
        DeleteBack = 16,
        DeleteForward = 17,
        DeleteWordBack = 18,
        DeleteWordForward = 19,
        DeleteToLineStart = 20,
        DeleteToLineEnd = 21,
        DeleteSelection = 22,
        Undo = 23,
        Redo = 24,
        Copy = 25,
        Cut = 26,
        Paste = 27,
        NewLine = 28,
        Tab = 29,
        Submit = 30,
        Cancel = 31,
        Next = 32,
        Previous = 33
    };

    enum class TextInputClause : std::int32_t
    {
        Typed = 0,
        Converted = 1,
        Target = 2
    };

    enum class TextInputPointer : std::int32_t
    {
        Press = 0,
        Drag = 1,
        Release = 2
    };

}


namespace gm_structs
{
    struct TextInputInfo;
    struct TextInputComposition;
    struct TextInputClauseInfo;
    struct TextInputRect;

    struct TextInputInfo
    {
        std::string backend;
        std::string method;
        bool composes;
        bool virtual_keyboard;
        bool blocks_keys;
        bool emoji_picker;
        bool autofill;
    };

    struct TextInputComposition
    {
        double start;
        double length;
        double caret;
        double clauses;
        std::string text;
    };

    struct TextInputClauseInfo
    {
        double start;
        double length;
        double style;
    };

    struct TextInputRect
    {
        double x;
        double y;
        double w;
        double h;
    };

}

namespace gm::wire::codec
{
    template<>
    inline void writeValue<gm_structs::TextInputInfo>(gm::byteio::IByteWriter& _buf, const gm_structs::TextInputInfo& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.backend);
        gm::wire::codec::writeValue(_buf, obj.method);
        gm::wire::codec::writeValue(_buf, obj.composes);
        gm::wire::codec::writeValue(_buf, obj.virtual_keyboard);
        gm::wire::codec::writeValue(_buf, obj.blocks_keys);
        gm::wire::codec::writeValue(_buf, obj.emoji_picker);
        gm::wire::codec::writeValue(_buf, obj.autofill);
    }

    template<>
    inline gm_structs::TextInputInfo readValue<gm_structs::TextInputInfo>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::TextInputInfo obj;
        obj.backend = gm::wire::codec::readValue<std::string>(_buf);
        obj.method = gm::wire::codec::readValue<std::string>(_buf);
        obj.composes = gm::wire::codec::readValue<bool>(_buf);
        obj.virtual_keyboard = gm::wire::codec::readValue<bool>(_buf);
        obj.blocks_keys = gm::wire::codec::readValue<bool>(_buf);
        obj.emoji_picker = gm::wire::codec::readValue<bool>(_buf);
        obj.autofill = gm::wire::codec::readValue<bool>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::TextInputComposition>(gm::byteio::IByteWriter& _buf, const gm_structs::TextInputComposition& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.start);
        gm::wire::codec::writeValue(_buf, obj.length);
        gm::wire::codec::writeValue(_buf, obj.caret);
        gm::wire::codec::writeValue(_buf, obj.clauses);
        gm::wire::codec::writeValue(_buf, obj.text);
    }

    template<>
    inline gm_structs::TextInputComposition readValue<gm_structs::TextInputComposition>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::TextInputComposition obj;
        obj.start = gm::wire::codec::readValue<double>(_buf);
        obj.length = gm::wire::codec::readValue<double>(_buf);
        obj.caret = gm::wire::codec::readValue<double>(_buf);
        obj.clauses = gm::wire::codec::readValue<double>(_buf);
        obj.text = gm::wire::codec::readValue<std::string>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::TextInputClauseInfo>(gm::byteio::IByteWriter& _buf, const gm_structs::TextInputClauseInfo& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.start);
        gm::wire::codec::writeValue(_buf, obj.length);
        gm::wire::codec::writeValue(_buf, obj.style);
    }

    template<>
    inline gm_structs::TextInputClauseInfo readValue<gm_structs::TextInputClauseInfo>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::TextInputClauseInfo obj;
        obj.start = gm::wire::codec::readValue<double>(_buf);
        obj.length = gm::wire::codec::readValue<double>(_buf);
        obj.style = gm::wire::codec::readValue<double>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::TextInputRect>(gm::byteio::IByteWriter& _buf, const gm_structs::TextInputRect& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.x);
        gm::wire::codec::writeValue(_buf, obj.y);
        gm::wire::codec::writeValue(_buf, obj.w);
        gm::wire::codec::writeValue(_buf, obj.h);
    }

    template<>
    inline gm_structs::TextInputRect readValue<gm_structs::TextInputRect>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::TextInputRect obj;
        obj.x = gm::wire::codec::readValue<double>(_buf);
        obj.y = gm::wire::codec::readValue<double>(_buf);
        obj.w = gm::wire::codec::readValue<double>(_buf);
        obj.h = gm::wire::codec::readValue<double>(_buf);
        return obj;
    }

}

namespace gm::wire::details
{
    template<>
    struct gm_struct_traits<gm_structs::TextInputInfo>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 0;
    };

    template<>
    struct gm_struct_traits<gm_structs::TextInputComposition>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 1;
    };

    template<>
    struct gm_struct_traits<gm_structs::TextInputClauseInfo>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 2;
    };

    template<>
    struct gm_struct_traits<gm_structs::TextInputRect>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 3;
    };

}

std::string text_input_get_version();
bool text_input_is_ready();
std::optional<gm_structs::TextInputInfo> text_input_get_info();
void text_input_shutdown();
std::int32_t text_input_create(const std::optional<gm::wire::GMFunction>& callback);
std::int32_t text_input_destroy(std::int32_t field);
bool text_input_exists(std::int32_t field);
std::int32_t text_input_set_option(std::int32_t field, std::int32_t option, double value);
double text_input_get_option(std::int32_t field, std::int32_t option);
std::int32_t text_input_set_allowed(std::int32_t field, std::string_view allowed, std::string_view blocked);
std::int32_t text_input_set_mask(std::int32_t field, std::string_view letter);
std::int32_t text_input_set_text(std::int32_t field, std::string_view text, bool keep_undo);
std::string text_input_get_text(std::int32_t field);
std::string text_input_get_text_part(std::int32_t field, double from, double to);
std::string text_input_get_selected_text(std::int32_t field);
double text_input_get_length(std::int32_t field);
std::int32_t text_input_insert(std::int32_t field, std::string_view text);
std::int32_t text_input_set_selection(std::int32_t field, double anchor, double caret);
double text_input_get_caret(std::int32_t field);
double text_input_get_anchor(std::int32_t field);
std::int32_t text_input_command(std::int32_t field, std::int32_t command, bool extend);
bool text_input_can_undo(std::int32_t field);
bool text_input_can_redo(std::int32_t field);
std::int32_t text_input_clear_undo(std::int32_t field);
std::optional<gm_structs::TextInputComposition> text_input_get_composition(std::int32_t field);
std::optional<gm_structs::TextInputClauseInfo> text_input_get_clause(std::int32_t field, std::int32_t index);
std::int32_t text_input_finish_composition(std::int32_t field, bool keep);
std::int32_t text_input_focus(std::int32_t field);
std::int32_t text_input_blur();
std::int32_t text_input_get_focus();
std::int32_t text_input_on_keyboard(const std::optional<gm::wire::GMFunction>& callback);
std::int32_t text_input_keyboard_show(bool show);
bool text_input_keyboard_is_visible();
double text_input_keyboard_get_height();
std::int32_t text_input_show_emoji_picker();
std::int32_t text_input_font_create(double line_height, bool kerning);
std::int32_t text_input_font_set_line_height(std::int32_t font, double line_height);
std::int32_t text_input_font_set_widths(std::int32_t font, gm::wire::GMBuffer buffer, double offset, std::int32_t count);
std::int32_t text_input_set_font(std::int32_t field, std::int32_t font);
std::string text_input_get_missing(std::int32_t field);
std::int32_t text_input_set_size(std::int32_t field, double width, double height);
std::int32_t text_input_set_place(std::int32_t field, double x, double y, double scale_x, double scale_y, double window_width, double window_height);
std::int32_t text_input_scroll_to(std::int32_t field, double x, double y);
double text_input_get_scroll_x(std::int32_t field);
double text_input_get_scroll_y(std::int32_t field);
double text_input_get_content_width(std::int32_t field);
double text_input_get_content_height(std::int32_t field);
double text_input_get_line_count(std::int32_t field);
std::optional<gm_structs::TextInputRect> text_input_get_rect(std::int32_t field, double index);
double text_input_index_at(std::int32_t field, double x, double y);
std::int32_t text_input_pointer(std::int32_t field, std::int32_t phase, double x, double y, bool extend);
double text_input_get_revision(std::int32_t field);
double text_input_get_view(std::int32_t field, gm::wire::GMBuffer buffer, double offset);
std::string text_input_get_visual(std::string_view text, std::int32_t direction);
std::int32_t text_input_simulate_text(std::string_view text);
std::int32_t text_input_simulate_composition(std::string_view text, double caret, double target_start, double target_length, bool commit);
std::int32_t text_input_simulate_key(std::int32_t key, std::int32_t modifiers);
