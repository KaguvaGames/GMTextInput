package com.gamemaker.ExtensionCore.ExtBridge;
import java.lang.String;
import java.nio.ByteBuffer;
import ${YYAndroidPackageName}.GMExtUtils;

public final class GMTextInputBridge {
    static {
        // this is the extension lib name
        System.loadLibrary("GMTextInput");
        nativeRegister();
    }
    // this registers the native functions on the C++ layer
    private static native void nativeRegister();

    public static String __EXT_JAVA__GetExtensionOption(String extName, String optName)
    {
        return GMExtUtils.GetExtensionOption(extName, optName);
    }

    public static native double __EXT_JNI__GMTextInput_invocation_handler(ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__GMTextInput_queue_buffer(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native String __EXT_JNI__text_input_get_version();
    public static native double __EXT_JNI__text_input_is_ready();
    public static native double __EXT_JNI__text_input_get_info(ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__text_input_shutdown();
    public static native double __EXT_JNI__text_input_create(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI__text_input_destroy(double field);
    public static native double __EXT_JNI__text_input_exists(double field);
    public static native double __EXT_JNI__text_input_set_option(double field, double option, double value);
    public static native double __EXT_JNI__text_input_get_option(double field, double option);
    public static native double __EXT_JNI__text_input_set_allowed(double field, String allowed, String blocked);
    public static native double __EXT_JNI__text_input_set_mask(double field, String letter);
    public static native double __EXT_JNI__text_input_set_text(double field, String text, double keep_undo);
    public static native String __EXT_JNI__text_input_get_text(double field);
    public static native String __EXT_JNI__text_input_get_text_part(double field, double from, double to);
    public static native String __EXT_JNI__text_input_get_selected_text(double field);
    public static native double __EXT_JNI__text_input_get_length(double field);
    public static native double __EXT_JNI__text_input_insert(double field, String text);
    public static native double __EXT_JNI__text_input_set_selection(double field, double anchor, double caret);
    public static native double __EXT_JNI__text_input_get_caret(double field);
    public static native double __EXT_JNI__text_input_get_anchor(double field);
    public static native double __EXT_JNI__text_input_command(double field, double command, double extend);
    public static native double __EXT_JNI__text_input_can_undo(double field);
    public static native double __EXT_JNI__text_input_can_redo(double field);
    public static native double __EXT_JNI__text_input_clear_undo(double field);
    public static native double __EXT_JNI__text_input_get_composition(double field, ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__text_input_get_clause(double field, double index, ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__text_input_finish_composition(double field, double keep);
    public static native double __EXT_JNI__text_input_focus(double field);
    public static native double __EXT_JNI__text_input_blur();
    public static native double __EXT_JNI__text_input_get_focus();
    public static native double __EXT_JNI__text_input_on_keyboard(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI__text_input_keyboard_show(double show);
    public static native double __EXT_JNI__text_input_keyboard_is_visible();
    public static native double __EXT_JNI__text_input_keyboard_get_height();
    public static native double __EXT_JNI__text_input_show_emoji_picker();
    public static native double __EXT_JNI__text_input_font_create(double line_height, double kerning);
    public static native double __EXT_JNI__text_input_font_set_line_height(double font, double line_height);
    public static native double __EXT_JNI__text_input_font_set_widths(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI__text_input_set_font(double field, double font);
    public static native String __EXT_JNI__text_input_get_missing(double field);
    public static native double __EXT_JNI__text_input_set_size(double field, double width, double height);
    public static native double __EXT_JNI__text_input_set_place(double field, double x, double y, double scale_x, double scale_y, double window_width, double window_height);
    public static native double __EXT_JNI__text_input_scroll_to(double field, double x, double y);
    public static native double __EXT_JNI__text_input_get_scroll_x(double field);
    public static native double __EXT_JNI__text_input_get_scroll_y(double field);
    public static native double __EXT_JNI__text_input_get_content_width(double field);
    public static native double __EXT_JNI__text_input_get_content_height(double field);
    public static native double __EXT_JNI__text_input_get_line_count(double field);
    public static native double __EXT_JNI__text_input_get_rect(double field, double index, ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__text_input_index_at(double field, double x, double y);
    public static native double __EXT_JNI__text_input_pointer(double field, double phase, double x, double y, double extend);
    public static native double __EXT_JNI__text_input_get_revision(double field);
    public static native double __EXT_JNI__text_input_get_view(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native String __EXT_JNI__text_input_get_visual(String text, double direction);
    public static native double __EXT_JNI__text_input_simulate_text(String text);
    public static native double __EXT_JNI__text_input_simulate_composition(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI__text_input_simulate_key(double key, double modifiers);
}