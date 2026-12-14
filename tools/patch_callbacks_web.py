"""Run after every extgen run (tools/mac/extgen.sh does): callbacks on HTML5.

GMTextInput_API.gml gives ExtensionCore the extension function __GMTextInput_invocation_handler as a value, which is undefined in a browser,
and strings that JavaScript wrote read as "" because GameMaker's used size of the buffer never moved."""
import pathlib

p = pathlib.Path(__file__).resolve().parents[1] / 'source/GMTextInput_gml/scripts/GMTextInput_API/GMTextInput_API.gml'
t = p.read_text(encoding='utf-8')
old = 'new __GMNativeFunctionDispatcher(__GMTextInput_invocation_handler, __GMTextInput_get_decoders());'
new = '''new __GMNativeFunctionDispatcher(function(_buffer, _size) {
        // tools/patch_callbacks_web.py
        var _n = __GMTextInput_invocation_handler(_buffer, _size);
        if (_n > 0 && os_browser != browser_not_a_browser)
        {
            var _b = __ext_core_get_async_buffer(); // writes "undefined" over the first byte
            buffer_set_used_size(_b, _n);
            buffer_poke(_b, 0, buffer_u8, EXT_CORE_GM_TYPE_ARRAY);
        }
        return _n;
    }, __GMTextInput_get_decoders());'''
if old in t:
    p.write_text(t.replace(old, new), encoding='utf-8', newline='\n')
    print('patched: GMTextInput_API.gml')
elif 'patch_callbacks_web' not in t:
    raise SystemExit('extgen changed the code this patches')

# A letter above U+FFFF (emoji) takes 6 bytes when a browser writes it to a buffer, but string_byte_length counts 4: everything behind it was read
# from the wrong place. The core joins the halves (fromUtf8)
import re
t = p.read_text(encoding='utf-8')
t, n = re.subn(r'buffer_write\((\w+), buffer_u32, string_byte_length\(([\w.]+)\)\);\n\s*buffer_write\(\1, buffer_string, \2\);', r'__text_input_put_text(\1, \2);', t)
if n:
    if 'function __text_input_put_text' not in t:
        t += '''
/// @ignore
function __text_input_put_text(_buffer, _text)
{
    // tools/patch_callbacks_web.py
    var _at = buffer_tell(_buffer);
    buffer_write(_buffer, buffer_u32, string_byte_length(_text));
    buffer_write(_buffer, buffer_string, _text);
    if (os_browser != browser_not_a_browser) buffer_poke(_buffer, _at, buffer_u32, buffer_tell(_buffer) - _at - 5);
}
'''
    p.write_text(t, encoding='utf-8', newline='\n')
    print(f'patched: {n} texts in GMTextInput_API.gml')

# The same for strings inside structs that functions return
p = p.parents[1] / 'ExtensionCore_api/ExtensionCore_api.gml'
t = p.read_text(encoding='utf-8')
old = 'buffer_poke(__internal_ret, 0, buffer_u8, EXT_CORE_GM_TYPE_UNDEFINED);\n'
new = old + '\tif (os_browser != browser_not_a_browser) buffer_set_used_size(__internal_ret, buffer_get_size(__internal_ret)); // tools/patch_callbacks_web.py\n'
if new not in t:
    if old not in t:
        raise SystemExit('extgen changed the code this patches')
    p.write_text(t.replace(old, new), encoding='utf-8', newline='\n')
    print('patched: ExtensionCore_api.gml')
