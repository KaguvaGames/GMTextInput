// ##### extgen :: Auto-generated file do not edit!! #####

#import "GMTextInputInternal_ios.h"
#import "native/GMTextInputInternal_exports.h"
#import <objc/runtime.h>


extern "C" const char* extOptGetString(char* _ext, char* _opt);

// Adapter: matches const signature expected by the C++ API
static const char* ExtOptGetString(const char* ext, const char* opt)
{
    return extOptGetString(const_cast<char*>(ext), const_cast<char*>(opt));
}

static BOOL GMIsSubclassOf(Class cls, Class base)
{
    for (Class c = cls; c != Nil; c = class_getSuperclass(c)) {
        if (c == base) return YES;
    }
    return NO;
}

static void GMInjectSelectorsIntoSubclass(Class subclass, Class base)
{
    // Build set of methods already defined on subclass
    unsigned subCount = 0;
    Method *subList = class_copyMethodList(subclass, &subCount);

    CFMutableSetRef owned = CFSetCreateMutable(kCFAllocatorDefault, 0, NULL);
    for (unsigned i = 0; i < subCount; ++i) {
        CFSetAddValue(owned, method_getName(subList[i]));
    }

    // Walk base class methods
    unsigned baseCount = 0;
    Method *baseList = class_copyMethodList(base, &baseCount);

    for (unsigned i = 0; i < baseCount; ++i) {
        SEL sel = method_getName(baseList[i]);
        const char *name = sel_getName(sel);

        // Only inject extension selectors (methods prefixed with __EXT_NATIVE__)
        if (!name || strncmp(name, "__EXT_NATIVE__", 13) != 0) continue;

        // Add only if subclass doesn't already have it
        if (!CFSetContainsValue(owned, sel)) {
            IMP imp = method_getImplementation(baseList[i]);
            const char *types = method_getTypeEncoding(baseList[i]);
            if (class_addMethod(subclass, sel, imp, types)) {
                CFSetAddValue(owned, sel);
            }
        }
    }

    if (subList) free(subList);
    if (baseList) free(baseList);
    if (owned) CFRelease(owned);
}

@implementation GMTextInputInternal

+ (void)load
{
    // Find all loaded classes
    int num = objc_getClassList(NULL, 0);
    if (num <= 0) return;

    Class *classes = (Class *)malloc(sizeof(Class) * (unsigned)num);
    num = objc_getClassList(classes, num);

    Class base = [GMTextInputInternal class];

    for (int i = 0; i < num; ++i) {
        Class cls = classes[i];
        if (cls == base) continue;

        // We only care about direct or indirect subclasses
        if (GMIsSubclassOf(cls, base)) {
            GMInjectSelectorsIntoSubclass(cls, base);
        }
    }

    free(classes);

    gm::details::GMRTRunnerInterface ri{};
    ri.ExtOptGetString = &ExtOptGetString;
    GMExtensionInitialise(&ri, sizeof(ri));
}

- (char*)__EXT_NATIVE__text_input_get_version
{
    return __EXT_NATIVE__text_input_get_version();
}
- (double)__EXT_NATIVE__text_input_is_ready
{
    return __EXT_NATIVE__text_input_is_ready();
}
- (double)__EXT_NATIVE__text_input_get_info:(char*)__ret_buffer arg1:(double)__ret_buffer_length
{
    return __EXT_NATIVE__text_input_get_info(__ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__text_input_shutdown
{
    return __EXT_NATIVE__text_input_shutdown();
}
- (double)__EXT_NATIVE__text_input_create:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__text_input_create(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__text_input_destroy:(double)field
{
    return __EXT_NATIVE__text_input_destroy(field);
}
- (double)__EXT_NATIVE__text_input_exists:(double)field
{
    return __EXT_NATIVE__text_input_exists(field);
}
- (double)__EXT_NATIVE__text_input_set_option:(double)field arg1:(double)option arg2:(double)value
{
    return __EXT_NATIVE__text_input_set_option(field, option, value);
}
- (double)__EXT_NATIVE__text_input_get_option:(double)field arg1:(double)option
{
    return __EXT_NATIVE__text_input_get_option(field, option);
}
- (double)__EXT_NATIVE__text_input_set_allowed:(double)field arg1:(char*)allowed arg2:(char*)blocked
{
    return __EXT_NATIVE__text_input_set_allowed(field, allowed, blocked);
}
- (double)__EXT_NATIVE__text_input_set_mask:(double)field arg1:(char*)letter
{
    return __EXT_NATIVE__text_input_set_mask(field, letter);
}
- (double)__EXT_NATIVE__text_input_set_text:(double)field arg1:(char*)text arg2:(double)keep_undo
{
    return __EXT_NATIVE__text_input_set_text(field, text, keep_undo);
}
- (char*)__EXT_NATIVE__text_input_get_text:(double)field
{
    return __EXT_NATIVE__text_input_get_text(field);
}
- (char*)__EXT_NATIVE__text_input_get_text_part:(double)field arg1:(double)from arg2:(double)to
{
    return __EXT_NATIVE__text_input_get_text_part(field, from, to);
}
- (char*)__EXT_NATIVE__text_input_get_selected_text:(double)field
{
    return __EXT_NATIVE__text_input_get_selected_text(field);
}
- (double)__EXT_NATIVE__text_input_get_length:(double)field
{
    return __EXT_NATIVE__text_input_get_length(field);
}
- (double)__EXT_NATIVE__text_input_insert:(double)field arg1:(char*)text
{
    return __EXT_NATIVE__text_input_insert(field, text);
}
- (double)__EXT_NATIVE__text_input_set_selection:(double)field arg1:(double)anchor arg2:(double)caret
{
    return __EXT_NATIVE__text_input_set_selection(field, anchor, caret);
}
- (double)__EXT_NATIVE__text_input_get_caret:(double)field
{
    return __EXT_NATIVE__text_input_get_caret(field);
}
- (double)__EXT_NATIVE__text_input_get_anchor:(double)field
{
    return __EXT_NATIVE__text_input_get_anchor(field);
}
- (double)__EXT_NATIVE__text_input_command:(double)field arg1:(double)command arg2:(double)extend
{
    return __EXT_NATIVE__text_input_command(field, command, extend);
}
- (double)__EXT_NATIVE__text_input_can_undo:(double)field
{
    return __EXT_NATIVE__text_input_can_undo(field);
}
- (double)__EXT_NATIVE__text_input_can_redo:(double)field
{
    return __EXT_NATIVE__text_input_can_redo(field);
}
- (double)__EXT_NATIVE__text_input_clear_undo:(double)field
{
    return __EXT_NATIVE__text_input_clear_undo(field);
}
- (double)__EXT_NATIVE__text_input_get_composition:(double)field arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length
{
    return __EXT_NATIVE__text_input_get_composition(field, __ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__text_input_get_clause:(double)field arg1:(double)index arg2:(char*)__ret_buffer arg3:(double)__ret_buffer_length
{
    return __EXT_NATIVE__text_input_get_clause(field, index, __ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__text_input_finish_composition:(double)field arg1:(double)keep
{
    return __EXT_NATIVE__text_input_finish_composition(field, keep);
}
- (double)__EXT_NATIVE__text_input_focus:(double)field
{
    return __EXT_NATIVE__text_input_focus(field);
}
- (double)__EXT_NATIVE__text_input_blur
{
    return __EXT_NATIVE__text_input_blur();
}
- (double)__EXT_NATIVE__text_input_get_focus
{
    return __EXT_NATIVE__text_input_get_focus();
}
- (double)__EXT_NATIVE__text_input_on_keyboard:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__text_input_on_keyboard(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__text_input_keyboard_show:(double)show
{
    return __EXT_NATIVE__text_input_keyboard_show(show);
}
- (double)__EXT_NATIVE__text_input_keyboard_is_visible
{
    return __EXT_NATIVE__text_input_keyboard_is_visible();
}
- (double)__EXT_NATIVE__text_input_keyboard_get_height
{
    return __EXT_NATIVE__text_input_keyboard_get_height();
}
- (double)__EXT_NATIVE__text_input_show_emoji_picker
{
    return __EXT_NATIVE__text_input_show_emoji_picker();
}
- (double)__EXT_NATIVE__text_input_font_create:(double)line_height arg1:(double)kerning
{
    return __EXT_NATIVE__text_input_font_create(line_height, kerning);
}
- (double)__EXT_NATIVE__text_input_font_set_line_height:(double)font arg1:(double)line_height
{
    return __EXT_NATIVE__text_input_font_set_line_height(font, line_height);
}
- (double)__EXT_NATIVE__text_input_font_set_widths:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__text_input_font_set_widths(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__text_input_set_font:(double)field arg1:(double)font
{
    return __EXT_NATIVE__text_input_set_font(field, font);
}
- (char*)__EXT_NATIVE__text_input_get_missing:(double)field
{
    return __EXT_NATIVE__text_input_get_missing(field);
}
- (double)__EXT_NATIVE__text_input_set_size:(double)field arg1:(double)width arg2:(double)height
{
    return __EXT_NATIVE__text_input_set_size(field, width, height);
}
- (double)__EXT_NATIVE__text_input_set_place:(double)field arg1:(double)x arg2:(double)y arg3:(double)scale_x arg4:(double)scale_y arg5:(double)window_width arg6:(double)window_height
{
    return __EXT_NATIVE__text_input_set_place(field, x, y, scale_x, scale_y, window_width, window_height);
}
- (double)__EXT_NATIVE__text_input_scroll_to:(double)field arg1:(double)x arg2:(double)y
{
    return __EXT_NATIVE__text_input_scroll_to(field, x, y);
}
- (double)__EXT_NATIVE__text_input_get_scroll_x:(double)field
{
    return __EXT_NATIVE__text_input_get_scroll_x(field);
}
- (double)__EXT_NATIVE__text_input_get_scroll_y:(double)field
{
    return __EXT_NATIVE__text_input_get_scroll_y(field);
}
- (double)__EXT_NATIVE__text_input_get_content_width:(double)field
{
    return __EXT_NATIVE__text_input_get_content_width(field);
}
- (double)__EXT_NATIVE__text_input_get_content_height:(double)field
{
    return __EXT_NATIVE__text_input_get_content_height(field);
}
- (double)__EXT_NATIVE__text_input_get_line_count:(double)field
{
    return __EXT_NATIVE__text_input_get_line_count(field);
}
- (double)__EXT_NATIVE__text_input_get_rect:(double)field arg1:(double)index arg2:(char*)__ret_buffer arg3:(double)__ret_buffer_length
{
    return __EXT_NATIVE__text_input_get_rect(field, index, __ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__text_input_index_at:(double)field arg1:(double)x arg2:(double)y
{
    return __EXT_NATIVE__text_input_index_at(field, x, y);
}
- (double)__EXT_NATIVE__text_input_pointer:(double)field arg1:(double)phase arg2:(double)x arg3:(double)y arg4:(double)extend
{
    return __EXT_NATIVE__text_input_pointer(field, phase, x, y, extend);
}
- (double)__EXT_NATIVE__text_input_get_revision:(double)field
{
    return __EXT_NATIVE__text_input_get_revision(field);
}
- (double)__EXT_NATIVE__text_input_get_view:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__text_input_get_view(__arg_buffer, __arg_buffer_length);
}
- (char*)__EXT_NATIVE__text_input_get_visual:(char*)text arg1:(double)direction
{
    return __EXT_NATIVE__text_input_get_visual(text, direction);
}
- (double)__EXT_NATIVE__text_input_simulate_text:(char*)text
{
    return __EXT_NATIVE__text_input_simulate_text(text);
}
- (double)__EXT_NATIVE__text_input_simulate_composition:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__text_input_simulate_composition(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__text_input_simulate_key:(double)key arg1:(double)modifiers
{
    return __EXT_NATIVE__text_input_simulate_key(key, modifiers);
}
- (double)__EXT_NATIVE__GMTextInput_invocation_handler:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__GMTextInput_invocation_handler(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__GMTextInput_queue_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__GMTextInput_queue_buffer(__arg_buffer, __arg_buffer_length);
}
@end

