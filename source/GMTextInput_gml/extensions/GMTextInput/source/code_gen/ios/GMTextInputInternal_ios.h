// ##### extgen :: Auto-generated file do not edit!! #####

#import <Foundation/Foundation.h>

@interface GMTextInputInternal : NSObject
- (char*)__EXT_NATIVE__text_input_get_version;
- (double)__EXT_NATIVE__text_input_is_ready;
- (double)__EXT_NATIVE__text_input_get_info:(char*)__ret_buffer arg1:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__text_input_shutdown;
- (double)__EXT_NATIVE__text_input_create:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__text_input_destroy:(double)field;
- (double)__EXT_NATIVE__text_input_exists:(double)field;
- (double)__EXT_NATIVE__text_input_set_option:(double)field arg1:(double)option arg2:(double)value;
- (double)__EXT_NATIVE__text_input_get_option:(double)field arg1:(double)option;
- (double)__EXT_NATIVE__text_input_set_allowed:(double)field arg1:(char*)allowed arg2:(char*)blocked;
- (double)__EXT_NATIVE__text_input_set_mask:(double)field arg1:(char*)letter;
- (double)__EXT_NATIVE__text_input_set_text:(double)field arg1:(char*)text arg2:(double)keep_undo;
- (char*)__EXT_NATIVE__text_input_get_text:(double)field;
- (char*)__EXT_NATIVE__text_input_get_text_part:(double)field arg1:(double)from arg2:(double)to;
- (char*)__EXT_NATIVE__text_input_get_selected_text:(double)field;
- (double)__EXT_NATIVE__text_input_get_length:(double)field;
- (double)__EXT_NATIVE__text_input_insert:(double)field arg1:(char*)text;
- (double)__EXT_NATIVE__text_input_set_selection:(double)field arg1:(double)anchor arg2:(double)caret;
- (double)__EXT_NATIVE__text_input_get_caret:(double)field;
- (double)__EXT_NATIVE__text_input_get_anchor:(double)field;
- (double)__EXT_NATIVE__text_input_command:(double)field arg1:(double)command arg2:(double)extend;
- (double)__EXT_NATIVE__text_input_can_undo:(double)field;
- (double)__EXT_NATIVE__text_input_can_redo:(double)field;
- (double)__EXT_NATIVE__text_input_clear_undo:(double)field;
- (double)__EXT_NATIVE__text_input_get_composition:(double)field arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__text_input_get_clause:(double)field arg1:(double)index arg2:(char*)__ret_buffer arg3:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__text_input_finish_composition:(double)field arg1:(double)keep;
- (double)__EXT_NATIVE__text_input_focus:(double)field;
- (double)__EXT_NATIVE__text_input_blur;
- (double)__EXT_NATIVE__text_input_get_focus;
- (double)__EXT_NATIVE__text_input_on_keyboard:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__text_input_keyboard_show:(double)show;
- (double)__EXT_NATIVE__text_input_keyboard_is_visible;
- (double)__EXT_NATIVE__text_input_keyboard_get_height;
- (double)__EXT_NATIVE__text_input_show_emoji_picker;
- (double)__EXT_NATIVE__text_input_font_create:(double)line_height arg1:(double)kerning;
- (double)__EXT_NATIVE__text_input_font_set_line_height:(double)font arg1:(double)line_height;
- (double)__EXT_NATIVE__text_input_font_set_widths:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__text_input_set_font:(double)field arg1:(double)font;
- (char*)__EXT_NATIVE__text_input_get_missing:(double)field;
- (double)__EXT_NATIVE__text_input_set_size:(double)field arg1:(double)width arg2:(double)height;
- (double)__EXT_NATIVE__text_input_set_place:(double)field arg1:(double)x arg2:(double)y arg3:(double)scale_x arg4:(double)scale_y arg5:(double)window_width arg6:(double)window_height;
- (double)__EXT_NATIVE__text_input_scroll_to:(double)field arg1:(double)x arg2:(double)y;
- (double)__EXT_NATIVE__text_input_get_scroll_x:(double)field;
- (double)__EXT_NATIVE__text_input_get_scroll_y:(double)field;
- (double)__EXT_NATIVE__text_input_get_content_width:(double)field;
- (double)__EXT_NATIVE__text_input_get_content_height:(double)field;
- (double)__EXT_NATIVE__text_input_get_line_count:(double)field;
- (double)__EXT_NATIVE__text_input_get_rect:(double)field arg1:(double)index arg2:(char*)__ret_buffer arg3:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__text_input_index_at:(double)field arg1:(double)x arg2:(double)y;
- (double)__EXT_NATIVE__text_input_pointer:(double)field arg1:(double)phase arg2:(double)x arg3:(double)y arg4:(double)extend;
- (double)__EXT_NATIVE__text_input_get_revision:(double)field;
- (double)__EXT_NATIVE__text_input_get_view:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (char*)__EXT_NATIVE__text_input_get_visual:(char*)text arg1:(double)direction;
- (double)__EXT_NATIVE__text_input_simulate_text:(char*)text;
- (double)__EXT_NATIVE__text_input_simulate_composition:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__text_input_simulate_key:(double)key arg1:(double)modifiers;
- (double)__EXT_NATIVE__GMTextInput_invocation_handler:(char*)__ret_buffer arg1:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__GMTextInput_queue_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
@end

