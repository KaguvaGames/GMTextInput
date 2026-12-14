# What `text_input_get_view` writes

For games that draw the text themselves instead of using `TextInputBox`. `__paint` in `GMTextInput_Tools` reads exactly this and is a good start.

Little endian, without padding; `buffer_read` in this order. Places are in the font's pixels, from the top left corner of the text's room
(`text_input_set_size`), after scrolling: they can be negative or outside the room, so draw on a surface or with a scissor.

| | Type | |
|---|---|---|
| caret | 3 × `buffer_f32` | x, y (its top), height. The height is also that of a line |
| scroll | 2 × `buffer_f32` | how far the text is scrolled, x and y |
| content | 2 × `buffer_f32` | width and height of the whole text: for a scroll bar |
| flags | `buffer_u32` | added up: 1 the field has the focus, 2 something is being composed, 4 the text is empty (show a placeholder), 8 something is selected, 16 text at the caret goes from right to left, 32 the caret is inside the room |
| counts | 3 × `buffer_u32` | how many marks, lines and chunks follow |
| marks | each 3 × `buffer_f32` | x, y, width of a part of the selection, one line high |
| lines | each 3 × `buffer_f32`, `buffer_u32` | x, y (the bottom of the line of text), width, and a `TextInputClause`: the line under a part of the composition |
| chunks | each 2 × `buffer_f32`, `buffer_u32`, `buffer_string` | x, y (top), 1 if selected, and letters for `draw_text` with `fa_left` and `fa_top` |

- A chunk is ready to be drawn from left to right: Arabic letters are joined, right-to-left text is turned round, a password is dots.
- A letter after 65535 (most emoji) is alone in its chunk. GameMaker's fonts can't have it: draw a picture instead, one line high.
- Only what can be seen is written, so the size doesn't grow with the text.

The call returns how many bytes it needs. If the buffer has less, make it larger and call again. Use a fixed buffer. In a browser, call
`buffer_set_used_size(buffer, bytes)` before reading.

A frame:

1. `text_input_set_size`, when the room changed, and `text_input_set_place`, always: the list of candidates opens there.
2. If `text_input_get_revision` is the same as last time, draw the old surface.
3. If it is below 0, letters wait for their widths: `text_input_measure(field, font)`.
4. `text_input_get_view`, and draw marks, lines, chunks and the caret. Let the caret blink by yourself.
