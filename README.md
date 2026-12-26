# GMTextInput

Text entry for GameMaker. `keyboard_string` gives you letters; this gives you a text field: a caret, a selection, the clipboard, undo, several lines, and the
system's input methods for Japanese, Chinese, Korean, accents, emoji and text from right to left. The game draws everything. Functions start with `text_input_`.

- **Input methods:** what is being composed appears in your field, with its clauses, and the list of candidates opens at the caret.
- **Editing:** what players know from every other program: words, lines, pages, double and triple clicks, undo in steps, Ctrl or Cmd as the platform has it.
- **Fields:** one line or many, length limits in characters or bytes, filters, passwords, read-only, Tab from field to field.
- **Phones:** e-mail, number, search and other keyboards, the action key, autocorrect, autofill, and the keyboard's height, so your interface can move up.
- **Ready to use:** `TextInputBox` draws itself, in your font and colours, and scrolls. Or draw it yourself from [a list of what is visible](docs/VIEW.md).

```gml
// Create
chat = new TextInputBox(40, 640, 800, 40, { font: fnt_chat, placeholder: "Say something", max_length: 200 }, function(_event, _box, _detail)
{
    if (_event != TextInputEvent.Submit) return;    // Enter, or a phone's action key
    send_message(_box.get_text());
    _box.set_text("");
});
chat.focus();

// Step                // Draw GUI             // Clean Up
chat.step();           chat.draw();            chat.destroy();
```

## When to use it

**A good choice for:**

- Chat, names and notes with a caret, selection, copy and paste, drawn in your game's own style.
- Players who write Japanese, Chinese or Korean, or Arabic and Hebrew from right to left.

**Better with something else:**

- A short name or number, once: GameMaker's get_string_async opens a ready window with no extension.
- Simple typing of a few letters on a computer: GameMaker's keyboard_string is enough.
- Drawing Hindi, Thai or Khmer text correctly: use GMHarfBuzz. Here players can type it, but its letters are drawn unjoined.

## Why not GameMaker's own

| In runtime 2024.14 | |
|---|---|
| `keyboard_string` | Text at the end only: no caret, selection, clipboard or undo. At most 1024 letters. On Windows no composition can be seen, on macOS and phones input methods mostly don't work |
| `keyboard_virtual_show` | Opens a phone's keyboard, with a type and an action key, for `keyboard_string`. Raises an error in browsers |
| `get_string_async` | A window of the system's, not in your game's style |
| `pfb-UserInterface` (YoYo's prefab) | Its text box shows `keyboard_string` |

GMTextInput doesn't use any of these, so they go on working for the rest of your game.

## Status

The autotest types, composes, selects, undoes, pastes and draws through the same code that the system calls. Its compositions
are made up by the test; the third column is what came from real input methods.

| Platform | Autotest (December 2026) | Input methods that were really tried | Not tried |
|---|---|---|---|
| Windows 10 (x64) | 187 of 187 | Microsoft Korean (한글, also ended by Space and by an arrow key), Microsoft Pinyin (你好, the candidates open at the caret), a password field with Korean on. `tests/ime_win.ps1`, the extension's own code in a small window | Japanese: that PC had no Japanese dictionary |
| macOS (Apple silicon) | 187 of 187 | Dead keys of a Spanish layout (´ a gives á) | Japanese, Chinese and Korean: `tests/ime_mac.sh` needs an unlocked screen |
| Linux (X11, Ubuntu 24.04) | 187 of 187 | IBus in the demo: Hangul (한글 안녕), Libpinyin (你好), Mozc (日本語, with its clauses). IBus is told the place of the caret | Fcitx, XWayland |
| HTML5 | 184 of 184 in headless Edge | Chromium's own path for input methods, driven through DevTools: Japanese, Korean, a cancelled composition, emoji | A phone's browser, Firefox, Safari |
| Android (arm64, Android 15 emulator) | 184 of 184 | Gboard, English: composition, suggestions, Send, capitals, the keyboard's height | Gboard in other languages |
| iOS (simulator, iOS 27.2) | 184 of 184 | None by hand. The system's keyboard was open during the test and corrected words | Input methods by hand |
| iPhone 13 (real phone) | 184 of 184 | None by hand: the self-test, with the system's keyboard open | Japanese, Chinese and Korean keyboards by hand |
| Pixel 9 (real phone, Android 17) | 182 of 182 | None by hand: the self-test, with Gboard open | The system's clipboard (left out on purpose: the phone is somebody's own, and its emulator passed it); Gboard in other languages |

The core has a test of its own (`tests/core_test.cpp`): 30,240 checks, with all of Unicode's test files for letters that belong together and for text from right to left.

## Fields

`new TextInputBox(x, y, width, height, options, callback)` or, to draw it yourself, `text_input_create_ext(options, callback)`. All options can be left out:

| Option | |
|---|---|
| `multiline`, `wrap`, `accept_tab`, `tab_width` | Several lines; whether long ones wrap; whether Tab writes a tab |
| `enter_submits` | With several lines: Enter sends, Shift+Enter makes a new line. For chats |
| `max_length`, `max_bytes` | Characters, or bytes of UTF-8 |
| `filter`, `allowed`, `blocked` | A `TextInputFilter`, and letters that may be typed besides or may not. They hold for players, also when they paste, and not for `set_text` |
| `password`, `mask_letter` | Dots instead of letters |
| `read_only` | Can be selected and copied |
| `tab_stop` | Order for the Tab key; 0 leaves the field out |
| `keyboard`, `return_key`, `capitals`, `autocorrect`, `autofill`, `no_learning` | For phones and browsers: `TextInputKeyboard`, `TextInputReturnKey`, `TextInputCapitals`, 0 / 1 / 2 for the player's setting / on / off, `TextInputAutofill` |
| `align`, `text_direction` | `TextInputAlign`, `TextInputDirection`. Without them, Arabic and Hebrew start at the right |
| `undo_limit`, `word_moves`, `blur_on_submit`, `text` | |
| `font`, `scale`, `padding`, `colors`, `placeholder`, `space`, `touch`, `draw_box` | Only for `TextInputBox`. `space: "room"` when it is drawn in the Draw event |

Places in a text count characters as `string_length` does; 0 is before the first. The caret never stops inside an emoji or between a letter and its accent.

**Events** go to `callback(event, field or box, detail)`. They never carry the text: ask with `text_input_get_text`.

| `TextInputEvent` | |
|---|---|
| `Focus`, `Blur` | |
| `Change` | The text is different, also when `set_text` did it. `detail`: its new length |
| `Selection` | Only the caret or the selection moved |
| `Composition` | `detail` letters are being composed; 0: it ended |
| `Submit`, `Cancel` | Enter or the action key; Escape |
| `Next`, `Previous` | Tab, Shift+Tab; `detail` is the field that has the focus now |
| `Above`, `Below` | Up in the first line, Down in the last: a chat can show its last message |
| `Refused` | `detail` says why, a `TextInputRefusal`. For a sound, or a field that shakes |

The same actions for buttons and gamepads: `text_input_command(field, TextInputCommand.Undo, false)`.

## While a field has the focus

- The game doesn't hear its keys: writing "wasd" moves nobody. `text_input_get_info().blocks_keys` is false on Linux, where `keyboard_check` still sees them: check
  `text_input_get_focus() == 0` there. F keys always pass.
- `text_input_get_text` contains what is still being composed. Wait for `Submit` before you use it: Enter during a composition belongs to the input method.
- One field has the focus. `text_input_blur()` ends it and closes a phone's keyboard.

## Phones

`text_input_keyboard_get_gui_height()` is how much of the GUI layer the keyboard covers; `text_input_on_keyboard(callback)` tells when that changes. The chat page of the
demo moves its field with it.

Autofill needs the right `autofill` option on each field; a browser or phone fills one field at a time, the focused one. On iOS, passwords of your website are offered when the app
has the *Associated Domains* entitlement.

In a browser, a phone opens its keyboard only during a touch. The extension sees to that for fields that were drawn lately; `text_input_focus` from a Step event works
on computers.

## Passwords

With `password: true`, the text isn't copied, kept for undo, drawn or sent in events, memory is overwritten when it is freed, and the system is told: input methods are switched off (Windows,
Linux), the Mac uses its secure input, phones use their password keyboards. The extension writes no text of any field to a log or a file. What your game does with
`text_input_get_text` is up to you; GameMaker's strings stay in memory until they are collected.

## Fonts

GameMaker's fonts need the letters in them. For Japanese, Chinese or Korean that means thousands; `tools/make_font.py` shows how the demo's font is made (9,000 letters on one
page). A letter that is missing keeps its place in the text and is drawn as the font's fallback.

- **Emoji** lie after letter 65535, where GameMaker's fonts end. Give pictures: `text_input_font_set_sprites(fnt_chat, { "😀": [spr_emoji, 0] })`.
- **Right-to-left text** outside fields: `draw_text(x, y, text_input_get_visual(text, TextInputDirection.Auto))` joins Arabic letters and puts everything in order.
- Scripts that need a shaping engine (Devanagari, Thai with stacked marks, Khmer and others) can be typed, edited and stored, and GameMaker draws their letters unjoined.

## Platforms

| | Through | Good to know |
|---|---|---|
| Windows | IMM32 | Every input method of today is a TSF service, and Windows hands what they do to IMM32 windows. That gives composition, clauses, reconversion and the place of the candidates; a TSF text store would add nothing a game sees. GameMaker switches input methods off since 2024.6; the extension switches them on for its fields only |
| macOS | NSTextInputClient | Also the accents of a held key, dictation and the emoji palette |
| Linux | XIM | IBus and Fcitx both speak it. The player's `XMODIFIERS` decides. Dead keys and Compose work without either. Only X11 windows, which GameMaker's are |
| Android | InputConnection | Android 6 or newer |
| iOS | UITextInput | iOS 15 or newer |
| HTML5 | An invisible input element at the caret | Browsers don't tell clauses: the whole composition is underlined. Copy and paste with the keyboard always work; `TextInputCommand.Paste` from a button asks the player for leave |

`text_input_show_emoji_picker()` opens Windows' and the Mac's panels.

## Building

extgen makes the glue from `source/GMTextInput_gml/extensions/GMTextInput/source/spec.gmidl`: `tools/mac/extgen.sh`, which also runs the patches it needs. Everything else is in `src`:
`core` (the same C++17 everywhere, also in browsers, as WebAssembly) and one file per system in `platform`.

| | |
|---|---|
| Core tests | `tests/run.sh [folder with Unicode's GraphemeBreakTest.txt and BidiCharacterTest.txt]` |
| Real input methods | `tests/ime_win.ps1`, `tests/ime_mac.sh` |
| Windows | `tools/windows/ti_build.ps1`, then `ti_run.ps1` for the autotest |
| macOS, iOS | `tools/mac/ti_run_mac.sh`; `AUTOTEST=1 tools/mac/ti_ios_build.sh`, then `ti_ios_sim.sh` |
| Linux | `tools/linux/ti_build.sh` |
| Android | `tools/windows/ti_android.ps1 -Root <repo> -Ndk <NDK r27 or newer>`, then `ti_apk.ps1 -Autotest` |
| HTML5 | `tools/web/build_wasm.sh`, then `run_web.sh` |

The demo tests itself with the environment variable `GMTEXTINPUT_AUTOTEST=1`, the argument `-autotest`, or in a browser `?autotest=1`.

## Support

GMTextInput is free, also in games that you sell (see the licence). If it helps your game, you can support Kaguva Games
on Ko-fi: https://ko-fi.com/kaguva. Tips pay for new extensions and test devices. They are never required.

## Licence

GMTextInput: free to use, also in games you sell. Your game's credits must say "Uses GMTextInput by Kaguva Games". See [LICENSE](LICENSE).
It contains SheenBidi (Apache 2.0): mention it in your credits.
