package com.gamemaker.ExtensionCore.ExtBridge;

import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.graphics.Matrix;
import android.graphics.Rect;
import android.os.Build;
import android.os.Bundle;
import android.text.Editable;
import android.text.InputType;
import android.text.Selection;
import android.text.SpannableStringBuilder;
import android.view.InputDevice;
import android.view.KeyCharacterMap;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowManager;
import android.view.autofill.AutofillValue;
import android.view.inputmethod.BaseInputConnection;
import android.view.inputmethod.CursorAnchorInfo;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.ExtractedText;
import android.view.inputmethod.ExtractedTextRequest;
import android.view.inputmethod.InputConnection;
import android.view.inputmethod.InputMethodInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.FrameLayout;

/**
 * GMTextInput on Android: a view that draws nothing and speaks with the keyboard through an InputConnection of its own, so composed
 * text, autocorrect, swiping and autofill work, and nothing that is typed reaches GameMaker's log. It holds the focused field's text;
 * src/platform/ti_platform_android.cpp is the other half. Views belong to the UI thread, the calls come from the game's.
 */
public final class GMTextInputView extends View {
    static { System.loadLibrary("GMTextInput"); }

    // seq: the last text of the game that arrived here. What was typed into an older one is dropped
    private static native void nativeStart(Class<?> self);
    private static native void nativeMirror(String text, int anchor, int caret, int compStart, int compEnd, int seq);
    private static native boolean nativeKey(int key, int modifiers);
    private static native void nativeCommand(int command);
    private static native void nativeTyped(String text);
    private static native void nativeKeyboard(boolean visible, float height);

    private static final int CMD_SELECT_ALL = 12, CMD_COPY = 25, CMD_CUT = 26, CMD_PASTE = 27, CMD_SUBMIT = 30;
    private static final int MULTILINE = 0, PASSWORD = 1, READONLY = 2, KEYBOARD = 6, RETURN = 7, CAPITALS = 8, AUTOCORRECT = 9, AUTOFILL = 10, NO_LEARNING = 11;

    private static Activity activity;
    private static GMTextInputView view;

    private final Editable text = new SpannableStringBuilder();
    private Connection connection;
    private View before;
    private boolean active, reported, monitoring;
    private int[] options = new int[22];
    private int seq, accent, softMode;
    private float reportedHeight, windowW, windowH, caretX, caretY, caretH;

    /** From GMTextInput.java, when the game starts. */
    public static void start(Activity a) {
        activity = a;
        nativeStart(GMTextInputView.class);
    }

    private GMTextInputView(Context c) {
        super(c);
        setFocusable(true);
        setFocusableInTouchMode(true);
        setClickable(false);
        setWillNotDraw(true);
        setId(View.generateViewId()); // autofill needs one
        if (Build.VERSION.SDK_INT >= 26) setDefaultFocusHighlightEnabled(false);
    }

    // =================================================================================================================
    // Calls from C++, on the game's thread
    // =================================================================================================================

    private interface Job { void run(GMTextInputView v); }

    private static void ui(final Job job) {
        final Activity a = activity;
        if (a == null) return;
        a.runOnUiThread(() -> {
            if (view == null) {
                view = new GMTextInputView(a);
                a.addContentView(view, new FrameLayout.LayoutParams(1, 1));
                view.getViewTreeObserver().addOnGlobalLayoutListener(() -> view.report());
            }
            job.run(view);
        });
    }

    /** what: 1 the text, 2 the options, 4 take the focus */
    static void update(final int what, final String s, final int anchor, final int caret, final int[] o, final int n) {
        ui(v -> v.set(what, s, anchor, caret, o, n));
    }
    static void place(final float x, final float y, final float w, final float h, final float cx, final float cy, final float ch, final float ww, final float wh) {
        ui(v -> v.put(x, y, w, h, cx, cy, ch, ww, wh));
    }
    static void leave() { ui(GMTextInputView::stop); }
    static void keyboard(final boolean show) { ui(v -> v.show(show)); }
    static void copy(final String s, final boolean secret) {
        ui(v -> {
            ClipboardManager m = (ClipboardManager) activity.getSystemService(Context.CLIPBOARD_SERVICE);
            if (m != null) m.setPrimaryClip(ClipData.newPlainText("", s));
        });
    }
    static void paste() {
        ui(v -> {
            ClipboardManager m = (ClipboardManager) activity.getSystemService(Context.CLIPBOARD_SERVICE);
            ClipData d = m == null ? null : m.getPrimaryClip();
            CharSequence s = d == null || d.getItemCount() == 0 ? null : d.getItemAt(0).coerceToText(activity);
            if (s != null && s.length() > 0 && v.active) nativeTyped(s.toString());
        });
    }
    /** The keyboard's name */
    static String method() {
        try {
            InputMethodManager m = (InputMethodManager) activity.getSystemService(Context.INPUT_METHOD_SERVICE);
            String id = android.provider.Settings.Secure.getString(activity.getContentResolver(), android.provider.Settings.Secure.DEFAULT_INPUT_METHOD);
            for (InputMethodInfo i : m.getEnabledInputMethodList()) if (i.getId().equals(id)) return i.loadLabel(activity.getPackageManager()).toString();
        } catch (Exception e) { /* it isn't told */ }
        return "";
    }

    // Tests: what a keyboard does
    static void testText(final String s) {
        ui(v -> {
            InputConnection c = v.connect();
            for (int i = 0; i < s.length() && c != null; ) {
                int n = Character.charCount(s.codePointAt(i));
                c.commitText(s.substring(i, i + n), 1);
                i += n;
            }
        });
    }
    static void testCompose(final String s, final int caret, final boolean commit) {
        ui(v -> {
            InputConnection c = v.connect();
            if (c == null) return;
            c.beginBatchEdit();
            if (commit) c.commitText(s, 1);
            else {
                c.setComposingText(s, 1);
                int from = BaseInputConnection.getComposingSpanStart(v.text);
                if (from >= 0) c.setSelection(from + caret, from + caret);
            }
            c.endBatchEdit();
        });
    }
    static void testKey(final int code, final int meta) {
        ui(v -> {
            long now = android.os.SystemClock.uptimeMillis();
            for (int action : new int[] {KeyEvent.ACTION_DOWN, KeyEvent.ACTION_UP})
                if (v.connect() != null) // the key may have taken the focus away
                    v.connect().sendKeyEvent(new KeyEvent(now, now, action, code, 0, meta, KeyCharacterMap.VIRTUAL_KEYBOARD, 0, KeyEvent.FLAG_SOFT_KEYBOARD, InputDevice.SOURCE_KEYBOARD));
        });
    }

    // =================================================================================================================
    // The UI thread
    // =================================================================================================================

    private InputMethodManager manager() { return (InputMethodManager) getContext().getSystemService(Context.INPUT_METHOD_SERVICE); }
    private InputConnection connect() { return connection != null ? connection : onCreateInputConnection(new EditorInfo()); }

    private void set(int what, String s, int anchor, int caret, int[] o, int n) {
        seq = n;
        boolean restart = (what & 6) != 0;
        if ((what & 6) != 0) {
            options = o;
            describe();
        }
        if ((what & 1) != 0) {
            boolean composing = BaseInputConnection.getComposingSpanStart(text) >= 0;
            if (composing || !s.contentEquals(text)) {
                BaseInputConnection.removeComposingSpans(text);
                text.replace(0, text.length(), s);
                restart = true; // it must forget what it knew
            }
            Selection.setSelection(text, Math.min(anchor, text.length()), Math.min(caret, text.length()));
        }
        if ((what & 4) != 0) {
            if (!active) {
                active = true;
                before = activity.getCurrentFocus();
                // the game moves its own things away from the keyboard: the system must not push the window up
                softMode = activity.getWindow().getAttributes().softInputMode;
                activity.getWindow().setSoftInputMode(Build.VERSION.SDK_INT >= 30 ? WindowManager.LayoutParams.SOFT_INPUT_ADJUST_NOTHING : WindowManager.LayoutParams.SOFT_INPUT_ADJUST_PAN);
            }
            requestFocus();
        }
        if (!active) return;
        if (restart) manager().restartInput(this);
        else tellKeyboard();
        if ((what & 4) != 0) show(options[READONLY] == 0);
    }

    private void stop() {
        if (!active) return;
        active = false;
        manager().hideSoftInputFromWindow(getWindowToken(), 0);
        text.clear();
        connection = null;
        if (before != null && before != this) before.requestFocus();
        else clearFocus();
        before = null;
        manager().restartInput(this);
        activity.getWindow().setSoftInputMode(softMode);
        later();
    }

    private void show(boolean on) {
        if (!active) return;
        if (on) {
            requestFocus();
            // the window may not have the focus yet, or the view is new: asked again a little later
            if (!manager().showSoftInput(this, 0)) postDelayed(() -> { if (active) manager().showSoftInput(this, 0); }, 150);
        } else manager().hideSoftInputFromWindow(getWindowToken(), 0);
        later();
    }

    // Window pixels of the game -> the content's
    private void put(float x, float y, float w, float h, float cx, float cy, float ch, float ww, float wh) {
        windowW = ww;
        windowH = wh;
        View all = (View) getParent();
        if (all == null || all.getWidth() == 0 || ww <= 0 || wh <= 0) return;
        float sx = all.getWidth() / ww, sy = all.getHeight() / wh;
        caretX = (cx - x) * sx;
        caretY = (cy - y) * sy;
        caretH = ch * sy;
        FrameLayout.LayoutParams p = (FrameLayout.LayoutParams) getLayoutParams();
        // before Android 11 the window would be pushed until the view is above the keyboard: it waits in the corner there
        boolean corner = Build.VERSION.SDK_INT < 30;
        int l = corner ? 0 : Math.round(x * sx), t = corner ? 0 : Math.round(y * sy), vw = corner ? 1 : Math.max(1, Math.round(w * sx)), vh = corner ? 1 : Math.max(1, Math.round(h * sy));
        if (p.leftMargin != l || p.topMargin != t || p.width != vw || p.height != vh) {
            p.gravity = android.view.Gravity.TOP | android.view.Gravity.LEFT;
            p.leftMargin = l; p.topMargin = t; p.width = vw; p.height = vh;
            setLayoutParams(p);
        }
        if (monitoring) tellAnchor();
    }

    private void describe() {
        if (Build.VERSION.SDK_INT < 26) return;
        String[] hints = {null, View.AUTOFILL_HINT_USERNAME, View.AUTOFILL_HINT_PASSWORD, "newPassword", View.AUTOFILL_HINT_EMAIL_ADDRESS, "smsOTPCode", View.AUTOFILL_HINT_NAME,
            "personGivenName", "personFamilyName", View.AUTOFILL_HINT_PHONE, View.AUTOFILL_HINT_POSTAL_ADDRESS, "addressLocality", View.AUTOFILL_HINT_POSTAL_CODE, "addressCountry"};
        String hint = options[AUTOFILL] < hints.length ? hints[options[AUTOFILL]] : null;
        if (hint == null) setAutofillHints((String[]) null); else setAutofillHints(hint);
        setImportantForAutofill(hint == null ? View.IMPORTANT_FOR_AUTOFILL_NO : View.IMPORTANT_FOR_AUTOFILL_YES);
    }
    @Override public int getAutofillType() { return options[AUTOFILL] != 0 ? View.AUTOFILL_TYPE_TEXT : View.AUTOFILL_TYPE_NONE; }
    @Override public AutofillValue getAutofillValue() { return options[AUTOFILL] != 0 ? AutofillValue.forText(text.toString()) : null; }
    @Override public void autofill(AutofillValue value) {
        if (!active || !value.isText()) return;
        text.replace(0, text.length(), value.getTextValue());
        Selection.setSelection(text, text.length());
        tell();
        manager().restartInput(this);
    }

    // =================================================================================================================
    // The keyboard
    // =================================================================================================================

    @Override public boolean onCheckIsTextEditor() { return active && options[READONLY] == 0; }

    @Override public InputConnection onCreateInputConnection(EditorInfo e) {
        if (!active) return null;
        boolean secret = options[PASSWORD] != 0;
        int type;
        switch (options[KEYBOARD]) {
            case 1: type = InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_EMAIL_ADDRESS; break;
            case 2: type = InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_URI; break;
            case 3: type = InputType.TYPE_CLASS_NUMBER | InputType.TYPE_NUMBER_FLAG_SIGNED; break;
            case 4: type = InputType.TYPE_CLASS_NUMBER | InputType.TYPE_NUMBER_FLAG_SIGNED | InputType.TYPE_NUMBER_FLAG_DECIMAL; break;
            case 5: type = InputType.TYPE_CLASS_PHONE; break;
            default: type = InputType.TYPE_CLASS_TEXT; break;
        }
        if (secret) type = (type & InputType.TYPE_MASK_CLASS) == InputType.TYPE_CLASS_NUMBER ? InputType.TYPE_CLASS_NUMBER | InputType.TYPE_NUMBER_VARIATION_PASSWORD
            : InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD;
        else if ((type & InputType.TYPE_MASK_CLASS) == InputType.TYPE_CLASS_TEXT) {
            type |= options[AUTOCORRECT] != 2 ? InputType.TYPE_TEXT_FLAG_AUTO_CORRECT : InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS;
            int[] capitals = {0, InputType.TYPE_TEXT_FLAG_CAP_WORDS, InputType.TYPE_TEXT_FLAG_CAP_SENTENCES, InputType.TYPE_TEXT_FLAG_CAP_CHARACTERS};
            if (options[KEYBOARD] != 1 && options[KEYBOARD] != 2) type |= capitals[options[CAPITALS] & 3];
            if (options[MULTILINE] != 0) type |= InputType.TYPE_TEXT_FLAG_MULTI_LINE;
        }
        e.inputType = type;
        int[] actions = {EditorInfo.IME_ACTION_DONE, EditorInfo.IME_ACTION_DONE, EditorInfo.IME_ACTION_GO, EditorInfo.IME_ACTION_NEXT, EditorInfo.IME_ACTION_SEARCH, EditorInfo.IME_ACTION_SEND};
        // no editor of its own over the whole screen: the game is what the player wants to see
        e.imeOptions = EditorInfo.IME_FLAG_NO_EXTRACT_UI | EditorInfo.IME_FLAG_NO_FULLSCREEN;
        if (options[MULTILINE] != 0 && options[RETURN] == 0) e.imeOptions |= EditorInfo.IME_ACTION_NONE | EditorInfo.IME_FLAG_NO_ENTER_ACTION;
        else e.imeOptions |= actions[Math.min(options[RETURN], 5)];
        // a keyboard would turn the action into a line end in a text of many lines
        if (options[MULTILINE] != 0 && options[RETURN] != 0) e.inputType &= ~InputType.TYPE_TEXT_FLAG_MULTI_LINE;
        if (secret || options[NO_LEARNING] != 0) e.imeOptions |= EditorInfo.IME_FLAG_NO_PERSONALIZED_LEARNING;
        if (options[KEYBOARD] == 7) e.imeOptions |= EditorInfo.IME_FLAG_FORCE_ASCII;
        e.initialSelStart = Math.max(0, Selection.getSelectionStart(text));
        e.initialSelEnd = Math.max(0, Selection.getSelectionEnd(text));
        if (Build.VERSION.SDK_INT >= 30 && !secret) e.setInitialSurroundingText(text);
        monitoring = false;
        return connection = new Connection();
    }

    private final class Connection extends BaseInputConnection {
        private int depth;
        private ExtractedTextRequest watching;

        Connection() { super(GMTextInputView.this, true); }
        private boolean mine() { return connection == this && active; }
        private boolean done(boolean r) {
            if (depth == 0 && mine()) { tell(); tellKeyboard(); }
            return r;
        }
        @Override public Editable getEditable() { return text; }
        @Override public boolean beginBatchEdit() { depth++; return true; }
        @Override public boolean endBatchEdit() {
            if (depth > 0) depth--;
            done(true);
            return depth > 0;
        }
        @Override public boolean commitText(CharSequence s, int at) {
            if (!mine()) return false;
            // some keyboards send the action key as a line end
            if (options[MULTILINE] == 0 && "\n".contentEquals(s)) { finishComposingText(); nativeCommand(CMD_SUBMIT); return true; }
            return done(super.commitText(s, at));
        }
        @Override public boolean setComposingText(CharSequence s, int at) { return mine() && done(super.setComposingText(s, at)); }
        @Override public boolean setComposingRegion(int a, int b) { return mine() && done(super.setComposingRegion(a, b)); }
        @Override public boolean finishComposingText() { return done(super.finishComposingText()); }
        @Override public boolean deleteSurroundingText(int a, int b) { return mine() && done(super.deleteSurroundingText(a, b)); }
        @Override public boolean deleteSurroundingTextInCodePoints(int a, int b) { return mine() && done(super.deleteSurroundingTextInCodePoints(a, b)); }
        @Override public boolean setSelection(int a, int b) { return mine() && done(super.setSelection(a, b)); }
        @Override public boolean performEditorAction(int action) {
            if (!mine()) return false;
            finishComposingText();
            nativeCommand(CMD_SUBMIT);
            return true;
        }
        @Override public boolean performContextMenuAction(int id) {
            int c = id == android.R.id.selectAll ? CMD_SELECT_ALL : id == android.R.id.copy ? CMD_COPY : id == android.R.id.cut ? CMD_CUT
                : id == android.R.id.paste || id == android.R.id.pasteAsPlainText ? CMD_PASTE : -1;
            if (c < 0 || !mine()) return false;
            nativeCommand(c);
            return true;
        }
        @Override public boolean sendKeyEvent(KeyEvent e) {
            if (!mine()) return false;
            if (!key(e)) return super.sendKeyEvent(e); // volume and so on
            return true;
        }
        @Override public ExtractedText getExtractedText(ExtractedTextRequest r, int flags) {
            if (options[PASSWORD] != 0) return null;
            if ((flags & GET_EXTRACTED_TEXT_MONITOR) != 0) watching = r;
            return extracted();
        }
        private ExtractedText extracted() {
            ExtractedText t = new ExtractedText();
            t.text = text.toString();
            t.partialStartOffset = t.partialEndOffset = -1;
            t.selectionStart = Math.max(0, Selection.getSelectionStart(text));
            t.selectionEnd = Math.max(0, Selection.getSelectionEnd(text));
            t.flags = options[MULTILINE] != 0 ? 0 : ExtractedText.FLAG_SINGLE_LINE;
            return t;
        }
        @Override public boolean requestCursorUpdates(int mode) {
            monitoring = (mode & InputConnection.CURSOR_UPDATE_MONITOR) != 0;
            if ((mode & InputConnection.CURSOR_UPDATE_IMMEDIATE) != 0) tellAnchor();
            return true;
        }
        @Override public boolean performPrivateCommand(String action, Bundle data) { return false; }
    }

    /** The text here -> the field */
    private void tell() {
        if (!active) return;
        int a = BaseInputConnection.getComposingSpanStart(text), b = BaseInputConnection.getComposingSpanEnd(text);
        nativeMirror(text.toString(), Math.max(0, Selection.getSelectionStart(text)), Math.max(0, Selection.getSelectionEnd(text)), Math.max(0, Math.min(a, b)), Math.max(0, Math.max(a, b)), seq);
    }
    private void tellKeyboard() {
        int from = Math.max(0, Selection.getSelectionStart(text)), to = Math.max(0, Selection.getSelectionEnd(text));
        manager().updateSelection(this, Math.min(from, to), Math.max(from, to), BaseInputConnection.getComposingSpanStart(text), BaseInputConnection.getComposingSpanEnd(text));
        if (connection != null && connection.watching != null) manager().updateExtractedText(this, connection.watching.token, connection.extracted());
        if (monitoring) tellAnchor();
    }
    /** Where the caret is, for keyboards that show their candidates beside it */
    private void tellAnchor() {
        int[] at = new int[2];
        getLocationOnScreen(at);
        Matrix m = new Matrix();
        m.setTranslate(at[0], at[1]);
        manager().updateCursorAnchorInfo(this, new CursorAnchorInfo.Builder().setMatrix(m)
            .setSelectionRange(Math.max(0, Selection.getSelectionStart(text)), Math.max(0, Selection.getSelectionEnd(text)))
            .setInsertionMarkerLocation(caretX, caretY, caretY + caretH * 0.8f, caretY + caretH, CursorAnchorInfo.FLAG_HAS_VISIBLE_REGION).build());
    }

    // =================================================================================================================
    // Real keys
    // =================================================================================================================

    private static int keyOf(int code) {
        switch (code) {
            case KeyEvent.KEYCODE_DEL: return 8;
            case KeyEvent.KEYCODE_TAB: return 9;
            case KeyEvent.KEYCODE_ENTER: case KeyEvent.KEYCODE_NUMPAD_ENTER: return 13;
            case KeyEvent.KEYCODE_ESCAPE: return 27;
            case KeyEvent.KEYCODE_PAGE_UP: return 33;
            case KeyEvent.KEYCODE_PAGE_DOWN: return 34;
            case KeyEvent.KEYCODE_MOVE_END: return 35;
            case KeyEvent.KEYCODE_MOVE_HOME: return 36;
            case KeyEvent.KEYCODE_DPAD_LEFT: return 37;
            case KeyEvent.KEYCODE_DPAD_UP: return 38;
            case KeyEvent.KEYCODE_DPAD_RIGHT: return 39;
            case KeyEvent.KEYCODE_DPAD_DOWN: return 40;
            case KeyEvent.KEYCODE_INSERT: return 45;
            case KeyEvent.KEYCODE_FORWARD_DEL: return 46;
            default: return 0;
        }
    }

    /** True: it was for the field */
    private boolean key(KeyEvent e) {
        if (!active || e.isSystem() || e.isFromSource(InputDevice.SOURCE_GAMEPAD) || e.isFromSource(InputDevice.SOURCE_JOYSTICK)) return false;
        int code = e.getKeyCode(), k = keyOf(code), modifiers = (e.isShiftPressed() ? 1 : 0) | (e.isCtrlPressed() ? 2 : 0) | (e.isAltPressed() ? 4 : 0) | (e.isMetaPressed() ? 8 : 0);
        if (k == 0 && e.isCtrlPressed() && code >= KeyEvent.KEYCODE_A && code <= KeyEvent.KEYCODE_Z) k = 'A' + code - KeyEvent.KEYCODE_A;
        int c = e.getUnicodeChar(e.getMetaState() & ~(KeyEvent.META_CTRL_MASK | KeyEvent.META_META_MASK));
        if (e.getAction() == KeyEvent.ACTION_MULTIPLE && code == KeyEvent.KEYCODE_UNKNOWN && e.getCharacters() != null) { connect().commitText(e.getCharacters(), 1); return true; }
        if (e.getAction() != KeyEvent.ACTION_DOWN) return k != 0 || c != 0;
        if (k != 0 && nativeKey(k, modifiers)) return true;
        if (k != 0 || c == 0 || e.isCtrlPressed() || e.isMetaPressed()) return k != 0;
        if ((c & KeyCharacterMap.COMBINING_ACCENT) != 0) { accent = c & KeyCharacterMap.COMBINING_ACCENT_MASK; return true; }
        if (accent != 0) {
            int both = KeyEvent.getDeadChar(accent, c);
            String s = both != 0 ? new String(Character.toChars(both)) : new String(Character.toChars(accent)) + new String(Character.toChars(c));
            accent = 0;
            connect().commitText(s, 1);
        } else connect().commitText(new String(Character.toChars(c)), 1);
        return true;
    }
    @Override public boolean onKeyDown(int code, KeyEvent e) { return key(e) || super.onKeyDown(code, e); }
    @Override public boolean onKeyUp(int code, KeyEvent e) { return key(e) || super.onKeyUp(code, e); }
    @Override public boolean onKeyMultiple(int code, int n, KeyEvent e) { return key(e) || super.onKeyMultiple(code, n, e); }
    @Override public boolean onTouchEvent(MotionEvent e) { return false; } // the game's

    @Override protected void onFocusChanged(boolean on, int direction, Rect r) {
        super.onFocusChanged(on, direction, r);
        if (!on && active) post(() -> { if (active && !isFocused() && hasWindowFocus()) requestFocus(); });
    }

    // =================================================================================================================
    // Its height
    // =================================================================================================================

    private void later() { for (int ms = 50; ms <= 1250; ms += 150) postDelayed(this::report, ms); }
    @Override public WindowInsets onApplyWindowInsets(WindowInsets i) { post(this::report); return super.onApplyWindowInsets(i); }

    private void report() {
        View all = activity.getWindow().getDecorView(), content = (View) getParent();
        if (content == null || all.getHeight() == 0) return;
        float h = 0;
        if (Build.VERSION.SDK_INT >= 30) {
            WindowInsets i = all.getRootWindowInsets();
            if (i != null && i.isVisible(WindowInsets.Type.ime())) h = i.getInsets(WindowInsets.Type.ime()).bottom;
        } else {
            Rect r = new Rect();
            all.getWindowVisibleDisplayFrame(r);
            int hidden = all.getRootView().getHeight() - r.bottom;
            if (hidden > all.getRootView().getHeight() * 0.15f) h = hidden;
        }
        if (h > 0) { // of the game's picture, which may end above the window
            int[] at = new int[2];
            content.getLocationInWindow(at);
            h = Math.max(0, h - (all.getHeight() - at[1] - content.getHeight()));
            if (windowH > 0 && content.getHeight() > 0) h = h * windowH / content.getHeight();
        }
        boolean on = h > 0;
        if (on == reported && Math.abs(h - reportedHeight) < 1) return;
        reported = on;
        reportedHeight = h;
        nativeKeyboard(on, h);
    }
}
