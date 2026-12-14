// ##### extgen :: Auto-generated file do not edit!! #####

// #####################################################################
// # Macros
// #####################################################################

// #####################################################################
// # Enums
// #####################################################################

enum TextInputError
{
    Ok = 0,
    InvalidField = -1,
    InvalidArgument = -2,
    NotSupported = -3,
    NotFocused = -4,
    NotAllowed = -5,
    Failed = -6
}

enum TextInputEvent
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
}

enum TextInputRefusal
{
    TooLong = 1,
    Filtered = 2,
    ReadOnly = 3,
    Secret = 4
}

enum TextInputOption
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
}

enum TextInputFilter
{
    None = 0,
    Digits = 1,
    Integer = 2,
    Decimal = 3,
    Letters = 4,
    Alphanumeric = 5,
    Ascii = 6,
    Identifier = 7
}

enum TextInputKeyboard
{
    Text = 0,
    Email = 1,
    Url = 2,
    Number = 3,
    Decimal = 4,
    Phone = 5,
    Search = 6,
    Ascii = 7
}

enum TextInputReturnKey
{
    Default = 0,
    Done = 1,
    Go = 2,
    Next = 3,
    Search = 4,
    Send = 5
}

enum TextInputCapitals
{
    None = 0,
    Words = 1,
    Sentences = 2,
    All = 3
}

enum TextInputAutofill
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
}

enum TextInputAlign
{
    Start = 0,
    Center = 1,
    Right = 2,
    Left = 3
}

enum TextInputDirection
{
    Auto = 0,
    LeftToRight = 1,
    RightToLeft = 2
}

enum TextInputCommand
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
}

enum TextInputClause
{
    Typed = 0,
    Converted = 1,
    Target = 2
}

enum TextInputPointer
{
    Press = 0,
    Drag = 1,
    Release = 2
}

// #####################################################################
// # Constructors
// #####################################################################

/**
 * @returns {Struct.TextInputInfo}
 */
function TextInputInfo() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 1852442490;

    self.backend = undefined;
    self.method = undefined;
    self.composes = undefined;
    self.virtual_keyboard = undefined;
    self.blocks_keys = undefined;
    self.emoji_picker = undefined;
    self.autofill = undefined;

}

/**
 * @returns {Struct.TextInputComposition}
 */
function TextInputComposition() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 3396962936;

    self.start = undefined;
    self.length = undefined;
    self.caret = undefined;
    self.clauses = undefined;
    self.text = undefined;

}

/**
 * @returns {Struct.TextInputClauseInfo}
 */
function TextInputClauseInfo() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 1440469723;

    self.start = undefined;
    self.length = undefined;
    self.style = undefined;

}

/**
 * @returns {Struct.TextInputRect}
 */
function TextInputRect() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 1530259504;

    self.x = undefined;
    self.y = undefined;
    self.w = undefined;
    self.h = undefined;

}

// #####################################################################
// # Codecs
// #####################################################################

/**
 * @func __TextInputInfo_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.TextInputInfo} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __TextInputInfo_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: backend, type: String
        if (!is_string(self.backend)) show_error($"{_where} :: self.backend expected string", true);
        __text_input_put_text(_buffer, self.backend);

        // field: method, type: String
        if (!is_string(self.method)) show_error($"{_where} :: self.method expected string", true);
        __text_input_put_text(_buffer, self.method);

        // field: composes, type: Bool
        if (!is_bool(self.composes)) show_error($"{_where} :: self.composes expected bool", true);
        buffer_write(_buffer, buffer_bool, self.composes);

        // field: virtual_keyboard, type: Bool
        if (!is_bool(self.virtual_keyboard)) show_error($"{_where} :: self.virtual_keyboard expected bool", true);
        buffer_write(_buffer, buffer_bool, self.virtual_keyboard);

        // field: blocks_keys, type: Bool
        if (!is_bool(self.blocks_keys)) show_error($"{_where} :: self.blocks_keys expected bool", true);
        buffer_write(_buffer, buffer_bool, self.blocks_keys);

        // field: emoji_picker, type: Bool
        if (!is_bool(self.emoji_picker)) show_error($"{_where} :: self.emoji_picker expected bool", true);
        buffer_write(_buffer, buffer_bool, self.emoji_picker);

        // field: autofill, type: Bool
        if (!is_bool(self.autofill)) show_error($"{_where} :: self.autofill expected bool", true);
        buffer_write(_buffer, buffer_bool, self.autofill);

    }
}

/**
 * @func __TextInputInfo_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.TextInputInfo}
 * @ignore
 */
function __TextInputInfo_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new TextInputInfo();
    with (_inst)
    {
        // field: backend, type: String
        buffer_read(_buffer, buffer_u32);
        self.backend = buffer_read(_buffer, buffer_string);

        // field: method, type: String
        buffer_read(_buffer, buffer_u32);
        self.method = buffer_read(_buffer, buffer_string);

        // field: composes, type: Bool
        self.composes = bool(buffer_read(_buffer, buffer_bool));

        // field: virtual_keyboard, type: Bool
        self.virtual_keyboard = bool(buffer_read(_buffer, buffer_bool));

        // field: blocks_keys, type: Bool
        self.blocks_keys = bool(buffer_read(_buffer, buffer_bool));

        // field: emoji_picker, type: Bool
        self.emoji_picker = bool(buffer_read(_buffer, buffer_bool));

        // field: autofill, type: Bool
        self.autofill = bool(buffer_read(_buffer, buffer_bool));

    }

    return _inst;
}

/**
 * @func __TextInputComposition_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.TextInputComposition} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __TextInputComposition_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: start, type: Float64
        if (!is_numeric(self.start)) show_error($"{_where} :: self.start expected number", true);
        buffer_write(_buffer, buffer_f64, self.start);

        // field: length, type: Float64
        if (!is_numeric(self.length)) show_error($"{_where} :: self.length expected number", true);
        buffer_write(_buffer, buffer_f64, self.length);

        // field: caret, type: Float64
        if (!is_numeric(self.caret)) show_error($"{_where} :: self.caret expected number", true);
        buffer_write(_buffer, buffer_f64, self.caret);

        // field: clauses, type: Float64
        if (!is_numeric(self.clauses)) show_error($"{_where} :: self.clauses expected number", true);
        buffer_write(_buffer, buffer_f64, self.clauses);

        // field: text, type: String
        if (!is_string(self.text)) show_error($"{_where} :: self.text expected string", true);
        __text_input_put_text(_buffer, self.text);

    }
}

/**
 * @func __TextInputComposition_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.TextInputComposition}
 * @ignore
 */
function __TextInputComposition_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new TextInputComposition();
    with (_inst)
    {
        // field: start, type: Float64
        self.start = buffer_read(_buffer, buffer_f64);

        // field: length, type: Float64
        self.length = buffer_read(_buffer, buffer_f64);

        // field: caret, type: Float64
        self.caret = buffer_read(_buffer, buffer_f64);

        // field: clauses, type: Float64
        self.clauses = buffer_read(_buffer, buffer_f64);

        // field: text, type: String
        buffer_read(_buffer, buffer_u32);
        self.text = buffer_read(_buffer, buffer_string);

    }

    return _inst;
}

/**
 * @func __TextInputClauseInfo_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.TextInputClauseInfo} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __TextInputClauseInfo_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: start, type: Float64
        if (!is_numeric(self.start)) show_error($"{_where} :: self.start expected number", true);
        buffer_write(_buffer, buffer_f64, self.start);

        // field: length, type: Float64
        if (!is_numeric(self.length)) show_error($"{_where} :: self.length expected number", true);
        buffer_write(_buffer, buffer_f64, self.length);

        // field: style, type: Float64
        if (!is_numeric(self.style)) show_error($"{_where} :: self.style expected number", true);
        buffer_write(_buffer, buffer_f64, self.style);

    }
}

/**
 * @func __TextInputClauseInfo_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.TextInputClauseInfo}
 * @ignore
 */
function __TextInputClauseInfo_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new TextInputClauseInfo();
    with (_inst)
    {
        // field: start, type: Float64
        self.start = buffer_read(_buffer, buffer_f64);

        // field: length, type: Float64
        self.length = buffer_read(_buffer, buffer_f64);

        // field: style, type: Float64
        self.style = buffer_read(_buffer, buffer_f64);

    }

    return _inst;
}

/**
 * @func __TextInputRect_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.TextInputRect} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __TextInputRect_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: x, type: Float64
        if (!is_numeric(self.x)) show_error($"{_where} :: self.x expected number", true);
        buffer_write(_buffer, buffer_f64, self.x);

        // field: y, type: Float64
        if (!is_numeric(self.y)) show_error($"{_where} :: self.y expected number", true);
        buffer_write(_buffer, buffer_f64, self.y);

        // field: w, type: Float64
        if (!is_numeric(self.w)) show_error($"{_where} :: self.w expected number", true);
        buffer_write(_buffer, buffer_f64, self.w);

        // field: h, type: Float64
        if (!is_numeric(self.h)) show_error($"{_where} :: self.h expected number", true);
        buffer_write(_buffer, buffer_f64, self.h);

    }
}

/**
 * @func __TextInputRect_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.TextInputRect}
 * @ignore
 */
function __TextInputRect_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new TextInputRect();
    with (_inst)
    {
        // field: x, type: Float64
        self.x = buffer_read(_buffer, buffer_f64);

        // field: y, type: Float64
        self.y = buffer_read(_buffer, buffer_f64);

        // field: w, type: Float64
        self.w = buffer_read(_buffer, buffer_f64);

        // field: h, type: Float64
        self.h = buffer_read(_buffer, buffer_f64);

    }

    return _inst;
}

// #####################################################################
// # Functions
// #####################################################################

// Skipping function text_input_get_version (no wrapper is required)


// Skipping function text_input_is_ready (no wrapper is required)


/**
 * @returns {Struct.TextInputInfo}
 */
function text_input_get_info()
{
    var __available__ = __GMTextInput_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __text_input_get_info(buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));

    var __result__ = undefined;
    if (buffer_read(__ret_buffer__, buffer_bool))
    {
        __result__ = __TextInputInfo_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    }
    else
    {
        __result__ = undefined;
    }
    return __result__;
}

// Skipping function text_input_shutdown (no wrapper is required)


/**
 * @param {Function} _callback
 * @returns {Real}
 */
function text_input_create(_callback)
{
    var __available__ = __GMTextInput_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMTextInput_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _callback, type: optional<Function>
    if (is_undefined(_callback))
    {
        buffer_write(__args_buffer__, buffer_bool, false);
    }
    else
    {
        buffer_write(__args_buffer__, buffer_bool, true);
        if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
        var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
        buffer_write(__args_buffer__, buffer_u64, _callback_handle);
    }

    var __return_value__ = __text_input_create(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function text_input_destroy (no wrapper is required)


// Skipping function text_input_exists (no wrapper is required)


// Skipping function text_input_set_option (no wrapper is required)


// Skipping function text_input_get_option (no wrapper is required)


// Skipping function text_input_set_allowed (no wrapper is required)


// Skipping function text_input_set_mask (no wrapper is required)


// Skipping function text_input_set_text (no wrapper is required)


// Skipping function text_input_get_text (no wrapper is required)


// Skipping function text_input_get_text_part (no wrapper is required)


// Skipping function text_input_get_selected_text (no wrapper is required)


// Skipping function text_input_get_length (no wrapper is required)


// Skipping function text_input_insert (no wrapper is required)


// Skipping function text_input_set_selection (no wrapper is required)


// Skipping function text_input_get_caret (no wrapper is required)


// Skipping function text_input_get_anchor (no wrapper is required)


// Skipping function text_input_command (no wrapper is required)


// Skipping function text_input_can_undo (no wrapper is required)


// Skipping function text_input_can_redo (no wrapper is required)


// Skipping function text_input_clear_undo (no wrapper is required)


/**
 * @param {Real} _field
 * @returns {Struct.TextInputComposition}
 */
function text_input_get_composition(_field)
{
    var __available__ = __GMTextInput_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __text_input_get_composition(_field, buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));

    var __result__ = undefined;
    if (buffer_read(__ret_buffer__, buffer_bool))
    {
        __result__ = __TextInputComposition_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    }
    else
    {
        __result__ = undefined;
    }
    return __result__;
}

/**
 * @param {Real} _field
 * @param {Real} _index
 * @returns {Struct.TextInputClauseInfo}
 */
function text_input_get_clause(_field, _index)
{
    var __available__ = __GMTextInput_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __text_input_get_clause(_field, _index, buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));

    var __result__ = undefined;
    if (buffer_read(__ret_buffer__, buffer_bool))
    {
        __result__ = __TextInputClauseInfo_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    }
    else
    {
        __result__ = undefined;
    }
    return __result__;
}

// Skipping function text_input_finish_composition (no wrapper is required)


// Skipping function text_input_focus (no wrapper is required)


// Skipping function text_input_blur (no wrapper is required)


// Skipping function text_input_get_focus (no wrapper is required)


/**
 * @param {Function} _callback
 * @returns {Real}
 */
function text_input_on_keyboard(_callback)
{
    var __available__ = __GMTextInput_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMTextInput_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _callback, type: optional<Function>
    if (is_undefined(_callback))
    {
        buffer_write(__args_buffer__, buffer_bool, false);
    }
    else
    {
        buffer_write(__args_buffer__, buffer_bool, true);
        if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
        var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
        buffer_write(__args_buffer__, buffer_u64, _callback_handle);
    }

    var __return_value__ = __text_input_on_keyboard(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function text_input_keyboard_show (no wrapper is required)


// Skipping function text_input_keyboard_is_visible (no wrapper is required)


// Skipping function text_input_keyboard_get_height (no wrapper is required)


// Skipping function text_input_show_emoji_picker (no wrapper is required)


// Skipping function text_input_font_create (no wrapper is required)


// Skipping function text_input_font_set_line_height (no wrapper is required)


/**
 * @param {Real} _font
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {Real} _count
 * @returns {Real}
 */
function text_input_font_set_widths(_font, _buffer, _offset, _count)
{
    var __available__ = __GMTextInput_is_available();
    if (!__available__) return;

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _font, type: Int32
    if (!is_numeric(_font)) show_error($"{_GMFUNCTION_} :: _font expected number", true);
    buffer_write(__args_buffer__, buffer_s32, _font);

    // param: _buffer, type: Buffer
    if (!buffer_exists(_buffer)) show_error($"{_GMFUNCTION_} :: _buffer expected Id.Buffer", true);
    __GMTextInput_queue_buffer(buffer_get_address(_buffer), buffer_get_size(_buffer));

    // param: _offset, type: Float64
    if (!is_numeric(_offset)) show_error($"{_GMFUNCTION_} :: _offset expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _offset);

    // param: _count, type: Int32
    if (!is_numeric(_count)) show_error($"{_GMFUNCTION_} :: _count expected number", true);
    buffer_write(__args_buffer__, buffer_s32, _count);

    var __return_value__ = __text_input_font_set_widths(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function text_input_set_font (no wrapper is required)


// Skipping function text_input_get_missing (no wrapper is required)


// Skipping function text_input_set_size (no wrapper is required)


// Skipping function text_input_set_place (no wrapper is required)


// Skipping function text_input_scroll_to (no wrapper is required)


// Skipping function text_input_get_scroll_x (no wrapper is required)


// Skipping function text_input_get_scroll_y (no wrapper is required)


// Skipping function text_input_get_content_width (no wrapper is required)


// Skipping function text_input_get_content_height (no wrapper is required)


// Skipping function text_input_get_line_count (no wrapper is required)


/**
 * @param {Real} _field
 * @param {Real} _index
 * @returns {Struct.TextInputRect}
 */
function text_input_get_rect(_field, _index)
{
    var __available__ = __GMTextInput_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __text_input_get_rect(_field, _index, buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));

    var __result__ = undefined;
    if (buffer_read(__ret_buffer__, buffer_bool))
    {
        __result__ = __TextInputRect_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    }
    else
    {
        __result__ = undefined;
    }
    return __result__;
}

// Skipping function text_input_index_at (no wrapper is required)


// Skipping function text_input_pointer (no wrapper is required)


// Skipping function text_input_get_revision (no wrapper is required)


/**
 * @param {Real} _field
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Real}
 */
function text_input_get_view(_field, _buffer, _offset)
{
    var __available__ = __GMTextInput_is_available();
    if (!__available__) return;

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _field, type: Int32
    if (!is_numeric(_field)) show_error($"{_GMFUNCTION_} :: _field expected number", true);
    buffer_write(__args_buffer__, buffer_s32, _field);

    // param: _buffer, type: Buffer
    if (!buffer_exists(_buffer)) show_error($"{_GMFUNCTION_} :: _buffer expected Id.Buffer", true);
    __GMTextInput_queue_buffer(buffer_get_address(_buffer), buffer_get_size(_buffer));

    // param: _offset, type: Float64
    if (!is_numeric(_offset)) show_error($"{_GMFUNCTION_} :: _offset expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _offset);

    var __return_value__ = __text_input_get_view(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function text_input_get_visual (no wrapper is required)


// Skipping function text_input_simulate_text (no wrapper is required)


/**
 * @param {String} _text
 * @param {Real} _caret
 * @param {Real} _target_start
 * @param {Real} _target_length
 * @param {Bool} _commit
 * @returns {Real}
 */
function text_input_simulate_composition(_text, _caret, _target_start, _target_length, _commit)
{
    var __available__ = __GMTextInput_is_available();
    if (!__available__) return;

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _text, type: String
    if (!is_string(_text)) show_error($"{_GMFUNCTION_} :: _text expected string", true);
    __text_input_put_text(__args_buffer__, _text);

    // param: _caret, type: Float64
    if (!is_numeric(_caret)) show_error($"{_GMFUNCTION_} :: _caret expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _caret);

    // param: _target_start, type: Float64
    if (!is_numeric(_target_start)) show_error($"{_GMFUNCTION_} :: _target_start expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _target_start);

    // param: _target_length, type: Float64
    if (!is_numeric(_target_length)) show_error($"{_GMFUNCTION_} :: _target_length expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _target_length);

    // param: _commit, type: Bool
    if (!is_bool(_commit)) show_error($"{_GMFUNCTION_} :: _commit expected bool", true);
    buffer_write(__args_buffer__, buffer_bool, _commit);

    var __return_value__ = __text_input_simulate_composition(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function text_input_simulate_key (no wrapper is required)


/// @ignore
function __GMTextInput_get_decoders()
{
    static __decoders__ = [
        __TextInputInfo_decode,
        __TextInputComposition_decode,
        __TextInputClauseInfo_decode,
        __TextInputRect_decode
    ];
    return __decoders__;
}
/// @ignore
function __GMTextInput_get_dispatcher()
{
    static __dispatcher__ = new __GMNativeFunctionDispatcher(function(_buffer, _size) {
        // tools/patch_callbacks_web.py
        var _n = __GMTextInput_invocation_handler(_buffer, _size);
        if (_n > 0 && os_browser != browser_not_a_browser)
        {
            var _b = __ext_core_get_async_buffer(); // writes "undefined" over the first byte
            buffer_set_used_size(_b, _n);
            buffer_poke(_b, 0, buffer_u8, EXT_CORE_GM_TYPE_ARRAY);
        }
        return _n;
    }, __GMTextInput_get_decoders());
    return __dispatcher__;
}
/// @ignore
function __GMTextInput_is_available()
{
    static __available__ = extension_exists("GMTextInput");
    return __available__;
}
// #####################################################################
// # Exports
// #####################################################################

#export TextInputError, TextInputEvent, TextInputRefusal, TextInputOption, TextInputFilter, TextInputKeyboard, TextInputReturnKey, TextInputCapitals, TextInputAutofill, TextInputAlign, TextInputDirection, TextInputCommand, TextInputClause, TextInputPointer, TextInputInfo, TextInputComposition, TextInputClauseInfo, TextInputRect, text_input_get_info, text_input_create, text_input_get_composition, text_input_get_clause, text_input_on_keyboard, text_input_font_set_widths, text_input_get_rect, text_input_get_view, text_input_simulate_composition

/// @ignore
function __text_input_put_text(_buffer, _text)
{
    // tools/patch_callbacks_web.py
    var _at = buffer_tell(_buffer);
    buffer_write(_buffer, buffer_u32, string_byte_length(_text));
    buffer_write(_buffer, buffer_string, _text);
    if (os_browser != browser_not_a_browser) buffer_poke(_buffer, _at, buffer_u32, buffer_tell(_buffer) - _at - 5);
}
