// ##### extgen :: Auto-generated file do not edit!! #####

#pragma once
#include "core/GMExtUtils.h"

// Internal function used for fetching dispatched function calls to GML
GMEXPORT double __EXT_NATIVE__GMTextInput_invocation_handler(char* __ret_buffer, double __ret_buffer_length);

// Internal function used for queueing buffers to native code
GMEXPORT double __EXT_NATIVE__GMTextInput_queue_buffer(char* __arg_buffer, double __arg_buffer_length);

GMEXPORT char* __EXT_NATIVE__text_input_get_version();
GMEXPORT double __EXT_NATIVE__text_input_is_ready();
GMEXPORT double __EXT_NATIVE__text_input_get_info(char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__text_input_shutdown();
GMEXPORT double __EXT_NATIVE__text_input_create(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__text_input_destroy(double field);
GMEXPORT double __EXT_NATIVE__text_input_exists(double field);
GMEXPORT double __EXT_NATIVE__text_input_set_option(double field, double option, double value);
GMEXPORT double __EXT_NATIVE__text_input_get_option(double field, double option);
GMEXPORT double __EXT_NATIVE__text_input_set_allowed(double field, char* allowed, char* blocked);
GMEXPORT double __EXT_NATIVE__text_input_set_mask(double field, char* letter);
GMEXPORT double __EXT_NATIVE__text_input_set_text(double field, char* text, double keep_undo);
GMEXPORT char* __EXT_NATIVE__text_input_get_text(double field);
GMEXPORT char* __EXT_NATIVE__text_input_get_text_part(double field, double from, double to);
GMEXPORT char* __EXT_NATIVE__text_input_get_selected_text(double field);
GMEXPORT double __EXT_NATIVE__text_input_get_length(double field);
GMEXPORT double __EXT_NATIVE__text_input_insert(double field, char* text);
GMEXPORT double __EXT_NATIVE__text_input_set_selection(double field, double anchor, double caret);
GMEXPORT double __EXT_NATIVE__text_input_get_caret(double field);
GMEXPORT double __EXT_NATIVE__text_input_get_anchor(double field);
GMEXPORT double __EXT_NATIVE__text_input_command(double field, double command, double extend);
GMEXPORT double __EXT_NATIVE__text_input_can_undo(double field);
GMEXPORT double __EXT_NATIVE__text_input_can_redo(double field);
GMEXPORT double __EXT_NATIVE__text_input_clear_undo(double field);
GMEXPORT double __EXT_NATIVE__text_input_get_composition(double field, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__text_input_get_clause(double field, double index, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__text_input_finish_composition(double field, double keep);
GMEXPORT double __EXT_NATIVE__text_input_focus(double field);
GMEXPORT double __EXT_NATIVE__text_input_blur();
GMEXPORT double __EXT_NATIVE__text_input_get_focus();
GMEXPORT double __EXT_NATIVE__text_input_on_keyboard(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__text_input_keyboard_show(double show);
GMEXPORT double __EXT_NATIVE__text_input_keyboard_is_visible();
GMEXPORT double __EXT_NATIVE__text_input_keyboard_get_height();
GMEXPORT double __EXT_NATIVE__text_input_show_emoji_picker();
GMEXPORT double __EXT_NATIVE__text_input_font_create(double line_height, double kerning);
GMEXPORT double __EXT_NATIVE__text_input_font_set_line_height(double font, double line_height);
GMEXPORT double __EXT_NATIVE__text_input_font_set_widths(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__text_input_set_font(double field, double font);
GMEXPORT char* __EXT_NATIVE__text_input_get_missing(double field);
GMEXPORT double __EXT_NATIVE__text_input_set_size(double field, double width, double height);
GMEXPORT double __EXT_NATIVE__text_input_set_place(double field, double x, double y, double scale_x, double scale_y, double window_width, double window_height);
GMEXPORT double __EXT_NATIVE__text_input_scroll_to(double field, double x, double y);
GMEXPORT double __EXT_NATIVE__text_input_get_scroll_x(double field);
GMEXPORT double __EXT_NATIVE__text_input_get_scroll_y(double field);
GMEXPORT double __EXT_NATIVE__text_input_get_content_width(double field);
GMEXPORT double __EXT_NATIVE__text_input_get_content_height(double field);
GMEXPORT double __EXT_NATIVE__text_input_get_line_count(double field);
GMEXPORT double __EXT_NATIVE__text_input_get_rect(double field, double index, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__text_input_index_at(double field, double x, double y);
GMEXPORT double __EXT_NATIVE__text_input_pointer(double field, double phase, double x, double y, double extend);
GMEXPORT double __EXT_NATIVE__text_input_get_revision(double field);
GMEXPORT double __EXT_NATIVE__text_input_get_view(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT char* __EXT_NATIVE__text_input_get_visual(char* text, double direction);
GMEXPORT double __EXT_NATIVE__text_input_simulate_text(char* text);
GMEXPORT double __EXT_NATIVE__text_input_simulate_composition(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__text_input_simulate_key(double key, double modifiers);

