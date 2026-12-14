package ${YYAndroidPackageName};
import static com.gamemaker.ExtensionCore.ExtBridge.GMTextInputBridge.*;
import java.lang.String;
import java.nio.ByteBuffer;

public class GMTextInputInternal extends RunnerSocial {
    public double __EXT_NATIVE__GMTextInput_invocation_handler(ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__GMTextInput_invocation_handler(__ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__GMTextInput_queue_buffer(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__GMTextInput_queue_buffer(__arg_buffer, __arg_buffer_length);
    }
    public String __EXT_NATIVE__text_input_get_version()
    {
        return __EXT_JNI__text_input_get_version();
    }
    public double __EXT_NATIVE__text_input_is_ready()
    {
        return __EXT_JNI__text_input_is_ready();
    }
    public double __EXT_NATIVE__text_input_get_info(ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__text_input_get_info(__ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__text_input_shutdown()
    {
        return __EXT_JNI__text_input_shutdown();
    }
    public double __EXT_NATIVE__text_input_create(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__text_input_create(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE__text_input_destroy(double field)
    {
        return __EXT_JNI__text_input_destroy(field);
    }
    public double __EXT_NATIVE__text_input_exists(double field)
    {
        return __EXT_JNI__text_input_exists(field);
    }
    public double __EXT_NATIVE__text_input_set_option(double field, double option, double value)
    {
        return __EXT_JNI__text_input_set_option(field, option, value);
    }
    public double __EXT_NATIVE__text_input_get_option(double field, double option)
    {
        return __EXT_JNI__text_input_get_option(field, option);
    }
    public double __EXT_NATIVE__text_input_set_allowed(double field, String allowed, String blocked)
    {
        return __EXT_JNI__text_input_set_allowed(field, allowed, blocked);
    }
    public double __EXT_NATIVE__text_input_set_mask(double field, String letter)
    {
        return __EXT_JNI__text_input_set_mask(field, letter);
    }
    public double __EXT_NATIVE__text_input_set_text(double field, String text, double keep_undo)
    {
        return __EXT_JNI__text_input_set_text(field, text, keep_undo);
    }
    public String __EXT_NATIVE__text_input_get_text(double field)
    {
        return __EXT_JNI__text_input_get_text(field);
    }
    public String __EXT_NATIVE__text_input_get_text_part(double field, double from, double to)
    {
        return __EXT_JNI__text_input_get_text_part(field, from, to);
    }
    public String __EXT_NATIVE__text_input_get_selected_text(double field)
    {
        return __EXT_JNI__text_input_get_selected_text(field);
    }
    public double __EXT_NATIVE__text_input_get_length(double field)
    {
        return __EXT_JNI__text_input_get_length(field);
    }
    public double __EXT_NATIVE__text_input_insert(double field, String text)
    {
        return __EXT_JNI__text_input_insert(field, text);
    }
    public double __EXT_NATIVE__text_input_set_selection(double field, double anchor, double caret)
    {
        return __EXT_JNI__text_input_set_selection(field, anchor, caret);
    }
    public double __EXT_NATIVE__text_input_get_caret(double field)
    {
        return __EXT_JNI__text_input_get_caret(field);
    }
    public double __EXT_NATIVE__text_input_get_anchor(double field)
    {
        return __EXT_JNI__text_input_get_anchor(field);
    }
    public double __EXT_NATIVE__text_input_command(double field, double command, double extend)
    {
        return __EXT_JNI__text_input_command(field, command, extend);
    }
    public double __EXT_NATIVE__text_input_can_undo(double field)
    {
        return __EXT_JNI__text_input_can_undo(field);
    }
    public double __EXT_NATIVE__text_input_can_redo(double field)
    {
        return __EXT_JNI__text_input_can_redo(field);
    }
    public double __EXT_NATIVE__text_input_clear_undo(double field)
    {
        return __EXT_JNI__text_input_clear_undo(field);
    }
    public double __EXT_NATIVE__text_input_get_composition(double field, ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__text_input_get_composition(field, __ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__text_input_get_clause(double field, double index, ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__text_input_get_clause(field, index, __ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__text_input_finish_composition(double field, double keep)
    {
        return __EXT_JNI__text_input_finish_composition(field, keep);
    }
    public double __EXT_NATIVE__text_input_focus(double field)
    {
        return __EXT_JNI__text_input_focus(field);
    }
    public double __EXT_NATIVE__text_input_blur()
    {
        return __EXT_JNI__text_input_blur();
    }
    public double __EXT_NATIVE__text_input_get_focus()
    {
        return __EXT_JNI__text_input_get_focus();
    }
    public double __EXT_NATIVE__text_input_on_keyboard(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__text_input_on_keyboard(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE__text_input_keyboard_show(double show)
    {
        return __EXT_JNI__text_input_keyboard_show(show);
    }
    public double __EXT_NATIVE__text_input_keyboard_is_visible()
    {
        return __EXT_JNI__text_input_keyboard_is_visible();
    }
    public double __EXT_NATIVE__text_input_keyboard_get_height()
    {
        return __EXT_JNI__text_input_keyboard_get_height();
    }
    public double __EXT_NATIVE__text_input_show_emoji_picker()
    {
        return __EXT_JNI__text_input_show_emoji_picker();
    }
    public double __EXT_NATIVE__text_input_font_create(double line_height, double kerning)
    {
        return __EXT_JNI__text_input_font_create(line_height, kerning);
    }
    public double __EXT_NATIVE__text_input_font_set_line_height(double font, double line_height)
    {
        return __EXT_JNI__text_input_font_set_line_height(font, line_height);
    }
    public double __EXT_NATIVE__text_input_font_set_widths(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__text_input_font_set_widths(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE__text_input_set_font(double field, double font)
    {
        return __EXT_JNI__text_input_set_font(field, font);
    }
    public String __EXT_NATIVE__text_input_get_missing(double field)
    {
        return __EXT_JNI__text_input_get_missing(field);
    }
    public double __EXT_NATIVE__text_input_set_size(double field, double width, double height)
    {
        return __EXT_JNI__text_input_set_size(field, width, height);
    }
    public double __EXT_NATIVE__text_input_set_place(double field, double x, double y, double scale_x, double scale_y, double window_width, double window_height)
    {
        return __EXT_JNI__text_input_set_place(field, x, y, scale_x, scale_y, window_width, window_height);
    }
    public double __EXT_NATIVE__text_input_scroll_to(double field, double x, double y)
    {
        return __EXT_JNI__text_input_scroll_to(field, x, y);
    }
    public double __EXT_NATIVE__text_input_get_scroll_x(double field)
    {
        return __EXT_JNI__text_input_get_scroll_x(field);
    }
    public double __EXT_NATIVE__text_input_get_scroll_y(double field)
    {
        return __EXT_JNI__text_input_get_scroll_y(field);
    }
    public double __EXT_NATIVE__text_input_get_content_width(double field)
    {
        return __EXT_JNI__text_input_get_content_width(field);
    }
    public double __EXT_NATIVE__text_input_get_content_height(double field)
    {
        return __EXT_JNI__text_input_get_content_height(field);
    }
    public double __EXT_NATIVE__text_input_get_line_count(double field)
    {
        return __EXT_JNI__text_input_get_line_count(field);
    }
    public double __EXT_NATIVE__text_input_get_rect(double field, double index, ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__text_input_get_rect(field, index, __ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__text_input_index_at(double field, double x, double y)
    {
        return __EXT_JNI__text_input_index_at(field, x, y);
    }
    public double __EXT_NATIVE__text_input_pointer(double field, double phase, double x, double y, double extend)
    {
        return __EXT_JNI__text_input_pointer(field, phase, x, y, extend);
    }
    public double __EXT_NATIVE__text_input_get_revision(double field)
    {
        return __EXT_JNI__text_input_get_revision(field);
    }
    public double __EXT_NATIVE__text_input_get_view(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__text_input_get_view(__arg_buffer, __arg_buffer_length);
    }
    public String __EXT_NATIVE__text_input_get_visual(String text, double direction)
    {
        return __EXT_JNI__text_input_get_visual(text, direction);
    }
    public double __EXT_NATIVE__text_input_simulate_text(String text)
    {
        return __EXT_JNI__text_input_simulate_text(text);
    }
    public double __EXT_NATIVE__text_input_simulate_composition(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__text_input_simulate_composition(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE__text_input_simulate_key(double key, double modifiers)
    {
        return __EXT_JNI__text_input_simulate_key(key, modifiers);
    }
}