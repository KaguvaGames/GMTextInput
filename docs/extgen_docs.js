/**
 * @function_partial text_input_get_version
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial text_input_is_ready
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial text_input_get_info
 * @returns {Struct.TextInputInfo}
 * @function_end
 */

/**
 * @function_partial text_input_shutdown
 * @function_end
 */

/**
 * @function_partial text_input_create
 * @param {Function} [callback]
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_destroy
 * @param {Real} field
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_exists
 * @param {Real} field
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial text_input_set_option
 * @param {Real} field
 * @param {Real} option
 * @param {Real} value
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_option
 * @param {Real} field
 * @param {Real} option
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_set_allowed
 * @param {Real} field
 * @param {String} allowed
 * @param {String} blocked
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_set_mask
 * @param {Real} field
 * @param {String} letter
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_set_text
 * @param {Real} field
 * @param {String} text
 * @param {Bool} keep_undo
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_text
 * @param {Real} field
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial text_input_get_text_part
 * @param {Real} field
 * @param {Real} from
 * @param {Real} to
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial text_input_get_selected_text
 * @param {Real} field
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial text_input_get_length
 * @param {Real} field
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_insert
 * @param {Real} field
 * @param {String} text
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_set_selection
 * @param {Real} field
 * @param {Real} anchor
 * @param {Real} caret
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_caret
 * @param {Real} field
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_anchor
 * @param {Real} field
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_command
 * @param {Real} field
 * @param {Real} command
 * @param {Bool} extend
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_can_undo
 * @param {Real} field
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial text_input_can_redo
 * @param {Real} field
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial text_input_clear_undo
 * @param {Real} field
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_composition
 * @param {Real} field
 * @returns {Struct.TextInputComposition}
 * @function_end
 */

/**
 * @function_partial text_input_get_clause
 * @param {Real} field
 * @param {Real} index
 * @returns {Struct.TextInputClauseInfo}
 * @function_end
 */

/**
 * @function_partial text_input_finish_composition
 * @param {Real} field
 * @param {Bool} keep
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_focus
 * @param {Real} field
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_blur
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_focus
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_on_keyboard
 * @param {Function} [callback]
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_keyboard_show
 * @param {Bool} show
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_keyboard_is_visible
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial text_input_keyboard_get_height
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_show_emoji_picker
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_font_create
 * @param {Real} line_height
 * @param {Bool} kerning
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_font_set_line_height
 * @param {Real} font
 * @param {Real} line_height
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_font_set_widths
 * @param {Real} font
 * @param {Buffer} buffer
 * @param {Real} offset
 * @param {Real} count
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_set_font
 * @param {Real} field
 * @param {Real} font
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_missing
 * @param {Real} field
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial text_input_set_size
 * @param {Real} field
 * @param {Real} width
 * @param {Real} height
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_set_place
 * @param {Real} field
 * @param {Real} x
 * @param {Real} y
 * @param {Real} scale_x
 * @param {Real} scale_y
 * @param {Real} window_width
 * @param {Real} window_height
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_scroll_to
 * @param {Real} field
 * @param {Real} x
 * @param {Real} y
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_scroll_x
 * @param {Real} field
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_scroll_y
 * @param {Real} field
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_content_width
 * @param {Real} field
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_content_height
 * @param {Real} field
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_line_count
 * @param {Real} field
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_rect
 * @param {Real} field
 * @param {Real} index
 * @returns {Struct.TextInputRect}
 * @function_end
 */

/**
 * @function_partial text_input_index_at
 * @param {Real} field
 * @param {Real} x
 * @param {Real} y
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_pointer
 * @param {Real} field
 * @param {Real} phase
 * @param {Real} x
 * @param {Real} y
 * @param {Bool} extend
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_revision
 * @param {Real} field
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_view
 * @param {Real} field
 * @param {Buffer} buffer
 * @param {Real} offset
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_get_visual
 * @param {String} text
 * @param {Real} direction
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial text_input_simulate_text
 * @param {String} text
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_simulate_composition
 * @param {String} text
 * @param {Real} caret
 * @param {Real} target_start
 * @param {Real} target_length
 * @param {Bool} commit
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial text_input_simulate_key
 * @param {Real} key
 * @param {Real} modifiers
 * @returns {Real}
 * @function_end
 */

/**
 * @struct_partial TextInputInfo
 * @member {String} backend
 * @member {String} method
 * @member {Bool} composes
 * @member {Bool} virtual_keyboard
 * @member {Bool} blocks_keys
 * @member {Bool} emoji_picker
 * @member {Bool} autofill
 * @struct_end
 */

/**
 * @struct_partial TextInputComposition
 * @member {Real} start
 * @member {Real} length
 * @member {Real} caret
 * @member {Real} clauses
 * @member {String} text
 * @struct_end
 */

/**
 * @struct_partial TextInputClauseInfo
 * @member {Real} start
 * @member {Real} length
 * @member {Real} style
 * @struct_end
 */

/**
 * @struct_partial TextInputRect
 * @member {Real} x
 * @member {Real} y
 * @member {Real} w
 * @member {Real} h
 * @struct_end
 */

/**
 * @enum_partial TextInputError
 * @member Ok
 * @member InvalidField
 * @member InvalidArgument
 * @member NotSupported
 * @member NotFocused
 * @member NotAllowed
 * @member Failed
 * @enum_end
 */

/**
 * @enum_partial TextInputEvent
 * @member Focus
 * @member Blur
 * @member Change
 * @member Selection
 * @member Composition
 * @member Submit
 * @member Cancel
 * @member Next
 * @member Previous
 * @member Above
 * @member Below
 * @member Refused
 * @enum_end
 */

/**
 * @enum_partial TextInputRefusal
 * @member TooLong
 * @member Filtered
 * @member ReadOnly
 * @member Secret
 * @enum_end
 */

/**
 * @enum_partial TextInputOption
 * @member Multiline
 * @member Password
 * @member ReadOnly
 * @member MaxLength
 * @member MaxBytes
 * @member Filter
 * @member Keyboard
 * @member ReturnKey
 * @member Capitals
 * @member Autocorrect
 * @member Autofill
 * @member NoLearning
 * @member EnterSubmits
 * @member BlurOnSubmit
 * @member TabStop
 * @member AcceptTab
 * @member Wrap
 * @member Align
 * @member Direction
 * @member TabWidth
 * @member UndoLimit
 * @member WordMoves
 * @enum_end
 */

/**
 * @enum_partial TextInputFilter
 * @member None
 * @member Digits
 * @member Integer
 * @member Decimal
 * @member Letters
 * @member Alphanumeric
 * @member Ascii
 * @member Identifier
 * @enum_end
 */

/**
 * @enum_partial TextInputKeyboard
 * @member Text
 * @member Email
 * @member Url
 * @member Number
 * @member Decimal
 * @member Phone
 * @member Search
 * @member Ascii
 * @enum_end
 */

/**
 * @enum_partial TextInputReturnKey
 * @member Default
 * @member Done
 * @member Go
 * @member Next
 * @member Search
 * @member Send
 * @enum_end
 */

/**
 * @enum_partial TextInputCapitals
 * @member None
 * @member Words
 * @member Sentences
 * @member All
 * @enum_end
 */

/**
 * @enum_partial TextInputAutofill
 * @member None
 * @member Username
 * @member Password
 * @member NewPassword
 * @member Email
 * @member OneTimeCode
 * @member Name
 * @member GivenName
 * @member FamilyName
 * @member Phone
 * @member Street
 * @member City
 * @member PostalCode
 * @member Country
 * @enum_end
 */

/**
 * @enum_partial TextInputAlign
 * @member Start
 * @member Center
 * @member Right
 * @member Left
 * @enum_end
 */

/**
 * @enum_partial TextInputDirection
 * @member Auto
 * @member LeftToRight
 * @member RightToLeft
 * @enum_end
 */

/**
 * @enum_partial TextInputCommand
 * @member Left
 * @member Right
 * @member WordLeft
 * @member WordRight
 * @member LineStart
 * @member LineEnd
 * @member Up
 * @member Down
 * @member PageUp
 * @member PageDown
 * @member Start
 * @member End
 * @member SelectAll
 * @member SelectWord
 * @member SelectLine
 * @member SelectNone
 * @member DeleteBack
 * @member DeleteForward
 * @member DeleteWordBack
 * @member DeleteWordForward
 * @member DeleteToLineStart
 * @member DeleteToLineEnd
 * @member DeleteSelection
 * @member Undo
 * @member Redo
 * @member Copy
 * @member Cut
 * @member Paste
 * @member NewLine
 * @member Tab
 * @member Submit
 * @member Cancel
 * @member Next
 * @member Previous
 * @enum_end
 */

/**
 * @enum_partial TextInputClause
 * @member Typed
 * @member Converted
 * @member Target
 * @enum_end
 */

/**
 * @enum_partial TextInputPointer
 * @member Press
 * @member Drag
 * @member Release
 * @enum_end
 */

