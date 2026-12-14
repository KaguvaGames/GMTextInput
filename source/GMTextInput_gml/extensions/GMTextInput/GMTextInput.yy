{
  "$GMExtension": "",
  "%Name": "GMTextInput",
  "androidactivityinject": null,
  "androidclassname": "GMTextInput",
  "androidcodeinjection": "",
  "androidinject": null,
  "androidmanifestinject": null,
  "androidPermissions": [],
  "androidProps": true,
  "androidsourcedir": "",
  "author": "",
  "classname": "GMTextInput",
  "copyToTargets": -1,
  "description": "Text entry: input methods, caret, selection, undo, phone keyboards",
  "exportToGame": true,
  "extensionVersion": "1.0.0",
  "files": [
    {
      "$GMExtensionFile": "v1",
      "%Name": "",
      "constants": [],
      "copyToTargets": -1,
      "filename": "GMTextInput.ext",
      "final": "text_input_shutdown",
      "functions": [
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_version",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {String}",
          "externalName": "__EXT_NATIVE__text_input_get_version",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_version",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 1
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_is_ready",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_is_ready",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_is_ready",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__text_input_get_info",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _ret_buffer\n@param {Real} _ret_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_info",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "__text_input_get_info",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_shutdown",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_shutdown",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_shutdown",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__text_input_create",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_create",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "__text_input_create",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_destroy",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_destroy",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_destroy",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_exists",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_exists",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_exists",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_set_option",
          "argCount": 3,
          "args": [
            2,
            2,
            2
          ],
          "documentation": "@param {Real} field\n@param {Real} option\n@param {Real} value\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_set_option",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_set_option",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_option",
          "argCount": 2,
          "args": [
            2,
            2
          ],
          "documentation": "@param {Real} field\n@param {Real} option\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_option",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_option",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_set_allowed",
          "argCount": 3,
          "args": [
            2,
            1,
            1
          ],
          "documentation": "@param {Real} field\n@param {String} allowed\n@param {String} blocked\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_set_allowed",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_set_allowed",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_set_mask",
          "argCount": 2,
          "args": [
            2,
            1
          ],
          "documentation": "@param {Real} field\n@param {String} letter\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_set_mask",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_set_mask",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_set_text",
          "argCount": 3,
          "args": [
            2,
            1,
            2
          ],
          "documentation": "@param {Real} field\n@param {String} text\n@param {Real} keep_undo\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_set_text",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_set_text",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_text",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {String}",
          "externalName": "__EXT_NATIVE__text_input_get_text",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_text",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 1
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_text_part",
          "argCount": 3,
          "args": [
            2,
            2,
            2
          ],
          "documentation": "@param {Real} field\n@param {Real} from\n@param {Real} to\n@returns {String}",
          "externalName": "__EXT_NATIVE__text_input_get_text_part",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_text_part",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 1
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_selected_text",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {String}",
          "externalName": "__EXT_NATIVE__text_input_get_selected_text",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_selected_text",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 1
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_length",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_length",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_length",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_insert",
          "argCount": 2,
          "args": [
            2,
            1
          ],
          "documentation": "@param {Real} field\n@param {String} text\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_insert",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_insert",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_set_selection",
          "argCount": 3,
          "args": [
            2,
            2,
            2
          ],
          "documentation": "@param {Real} field\n@param {Real} anchor\n@param {Real} caret\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_set_selection",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_set_selection",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_caret",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_caret",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_caret",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_anchor",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_anchor",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_anchor",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_command",
          "argCount": 3,
          "args": [
            2,
            2,
            2
          ],
          "documentation": "@param {Real} field\n@param {Real} command\n@param {Real} extend\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_command",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_command",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_can_undo",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_can_undo",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_can_undo",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_can_redo",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_can_redo",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_can_redo",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_clear_undo",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_clear_undo",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_clear_undo",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__text_input_get_composition",
          "argCount": 3,
          "args": [
            2,
            1,
            2
          ],
          "documentation": "@param {Real} field\n@param {Pointer} _ret_buffer\n@param {Real} _ret_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_composition",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "__text_input_get_composition",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__text_input_get_clause",
          "argCount": 4,
          "args": [
            2,
            2,
            1,
            2
          ],
          "documentation": "@param {Real} field\n@param {Real} index\n@param {Pointer} _ret_buffer\n@param {Real} _ret_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_clause",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "__text_input_get_clause",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_finish_composition",
          "argCount": 2,
          "args": [
            2,
            2
          ],
          "documentation": "@param {Real} field\n@param {Real} keep\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_finish_composition",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_finish_composition",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_focus",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_focus",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_focus",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_blur",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_blur",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_blur",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_focus",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_focus",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_focus",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__text_input_on_keyboard",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_on_keyboard",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "__text_input_on_keyboard",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_keyboard_show",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} show\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_keyboard_show",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_keyboard_show",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_keyboard_is_visible",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_keyboard_is_visible",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_keyboard_is_visible",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_keyboard_get_height",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_keyboard_get_height",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_keyboard_get_height",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_show_emoji_picker",
          "argCount": 0,
          "args": [],
          "documentation": "@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_show_emoji_picker",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_show_emoji_picker",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_font_create",
          "argCount": 2,
          "args": [
            2,
            2
          ],
          "documentation": "@param {Real} line_height\n@param {Real} kerning\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_font_create",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_font_create",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_font_set_line_height",
          "argCount": 2,
          "args": [
            2,
            2
          ],
          "documentation": "@param {Real} font\n@param {Real} line_height\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_font_set_line_height",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_font_set_line_height",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__text_input_font_set_widths",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_font_set_widths",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "__text_input_font_set_widths",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_set_font",
          "argCount": 2,
          "args": [
            2,
            2
          ],
          "documentation": "@param {Real} field\n@param {Real} font\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_set_font",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_set_font",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_missing",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {String}",
          "externalName": "__EXT_NATIVE__text_input_get_missing",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_missing",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 1
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_set_size",
          "argCount": 3,
          "args": [
            2,
            2,
            2
          ],
          "documentation": "@param {Real} field\n@param {Real} width\n@param {Real} height\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_set_size",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_set_size",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_set_place",
          "argCount": 7,
          "args": [
            2,
            2,
            2,
            2,
            2,
            2,
            2
          ],
          "documentation": "@param {Real} field\n@param {Real} x\n@param {Real} y\n@param {Real} scale_x\n@param {Real} scale_y\n@param {Real} window_width\n@param {Real} window_height\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_set_place",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_set_place",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_scroll_to",
          "argCount": 3,
          "args": [
            2,
            2,
            2
          ],
          "documentation": "@param {Real} field\n@param {Real} x\n@param {Real} y\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_scroll_to",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_scroll_to",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_scroll_x",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_scroll_x",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_scroll_x",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_scroll_y",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_scroll_y",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_scroll_y",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_content_width",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_content_width",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_content_width",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_content_height",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_content_height",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_content_height",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_line_count",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_line_count",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_line_count",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__text_input_get_rect",
          "argCount": 4,
          "args": [
            2,
            2,
            1,
            2
          ],
          "documentation": "@param {Real} field\n@param {Real} index\n@param {Pointer} _ret_buffer\n@param {Real} _ret_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_rect",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "__text_input_get_rect",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_index_at",
          "argCount": 3,
          "args": [
            2,
            2,
            2
          ],
          "documentation": "@param {Real} field\n@param {Real} x\n@param {Real} y\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_index_at",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_index_at",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_pointer",
          "argCount": 5,
          "args": [
            2,
            2,
            2,
            2,
            2
          ],
          "documentation": "@param {Real} field\n@param {Real} phase\n@param {Real} x\n@param {Real} y\n@param {Real} extend\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_pointer",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_pointer",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_revision",
          "argCount": 1,
          "args": [
            2
          ],
          "documentation": "@param {Real} field\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_revision",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_revision",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__text_input_get_view",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_get_view",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "__text_input_get_view",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_get_visual",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {String} text\n@param {Real} direction\n@returns {String}",
          "externalName": "__EXT_NATIVE__text_input_get_visual",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_get_visual",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 1
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_simulate_text",
          "argCount": 1,
          "args": [
            1
          ],
          "documentation": "@param {String} text\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_simulate_text",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_simulate_text",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__text_input_simulate_composition",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _arg_buffer\n@param {Real} _arg_buffer_length\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_simulate_composition",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "__text_input_simulate_composition",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "text_input_simulate_key",
          "argCount": 2,
          "args": [
            2,
            2
          ],
          "documentation": "@param {Real} key\n@param {Real} modifiers\n@returns {Real}",
          "externalName": "__EXT_NATIVE__text_input_simulate_key",
          "help": "",
          "hidden": false,
          "kind": 4,
          "name": "text_input_simulate_key",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__GMTextInput_invocation_handler",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _buffer_ptr\n@param {Real} _buffer_size",
          "externalName": "__EXT_NATIVE__GMTextInput_invocation_handler",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "__GMTextInput_invocation_handler",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        },
        {
          "$GMExtensionFunction": "",
          "%Name": "__GMTextInput_queue_buffer",
          "argCount": 2,
          "args": [
            1,
            2
          ],
          "documentation": "@param {Pointer} _buffer_ptr\n@param {Real} _buffer_size",
          "externalName": "__EXT_NATIVE__GMTextInput_queue_buffer",
          "help": "",
          "hidden": true,
          "kind": 4,
          "name": "__GMTextInput_queue_buffer",
          "resourceType": "GMExtensionFunction",
          "resourceVersion": "2.0",
          "returnType": 2
        }
      ],
      "init": "",
      "kind": 4,
      "name": "",
      "origname": "",
      "ProxyFiles": [
        {
          "$GMProxyFile": "",
          "%Name": "GMTextInput.js",
          "name": "GMTextInput.js",
          "resourceType": "GMProxyFile",
          "resourceVersion": "2.0",
          "TargetMask": 5
        },
        {
          "$GMProxyFile": "",
          "%Name": "GMTextInput.dll",
          "name": "GMTextInput.dll",
          "resourceType": "GMProxyFile",
          "resourceVersion": "2.0",
          "TargetMask": 6
        },
        {
          "$GMProxyFile": "",
          "%Name": "libGMTextInput.dylib",
          "name": "libGMTextInput.dylib",
          "resourceType": "GMProxyFile",
          "resourceVersion": "2.0",
          "TargetMask": 1
        },
        {
          "$GMProxyFile": "",
          "%Name": "libGMTextInput.so",
          "name": "libGMTextInput.so",
          "resourceType": "GMProxyFile",
          "resourceVersion": "2.0",
          "TargetMask": 7
        }
      ],
      "resourceType": "GMExtensionFile",
      "resourceVersion": "2.0",
      "uncompress": false,
      "usesRunnerInterface": false
    }
  ],
  "gradleinject": null,
  "hasConvertedCodeInjection": true,
  "helpfile": "",
  "HTML5CodeInjection": "",
  "html5Props": false,
  "IncludedResources": [],
  "installdir": "",
  "iosCocoaPodDependencies": "",
  "iosCocoaPods": "",
  "ioscodeinjection": "",
  "iosdelegatename": "",
  "iosplistinject": "",
  "iosProps": true,
  "iosSystemFrameworkEntries": [],
  "iosThirdPartyFrameworkEntries": [
    {
      "$GMExtensionFrameworkEntry": "",
      "%Name": "GMTextInput.xcframework",
      "embed": 0,
      "name": "GMTextInput.xcframework",
      "resourceType": "GMExtensionFrameworkEntry",
      "resourceVersion": "2.0",
      "weakReference": false
    }
  ],
  "license": "Zlib",
  "maccompilerflags": "",
  "maclinkerflags": "-ObjC",
  "macsourcedir": "",
  "name": "GMTextInput",
  "options": [],
  "optionsFile": "options.json",
  "packageId": "",
  "parent": {
    "name": "GMTextInput",
    "path": "folders/GMTextInput.yy"
  },
  "productId": "",
  "resourceType": "GMExtension",
  "resourceVersion": "2.0",
  "sourcedir": "",
  "supportedTargets": -1,
  "tvosclassname": null,
  "tvosCocoaPodDependencies": "",
  "tvosCocoaPods": "",
  "tvoscodeinjection": "",
  "tvosdelegatename": null,
  "tvosmaccompilerflags": "",
  "tvosmaclinkerflags": "",
  "tvosplistinject": null,
  "tvosProps": false,
  "tvosSystemFrameworkEntries": [],
  "tvosThirdPartyFrameworkEntries": []
}