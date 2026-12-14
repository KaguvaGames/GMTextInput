// Android: the C++ half of AndroidSource/Java/GMTextInputView.java, which holds a copy of the focused field's text for the keyboard.
// The game runs on one thread and the view on another, so every text that goes there has a number, and what was typed into an older one
// doesn't overwrite a newer.
#if defined(__ANDROID__)
#include "ti_keys.h"

#include <jni.h>

#include <algorithm>
#include <atomic>

using namespace gmtextinput;

namespace
{

JavaVM* g_vm = nullptr;
jclass g_class = nullptr;
std::atomic<int> g_sent{0};

struct Env
{
    JNIEnv* e = nullptr;
    bool attached = false;
    Env()
    {
        if (g_vm && g_vm->GetEnv(reinterpret_cast<void**>(&e), JNI_VERSION_1_6) == JNI_EDETACHED)
            attached = g_vm->AttachCurrentThread(&e, nullptr) == JNI_OK;
    }
    ~Env()
    {
        if (e && e->ExceptionCheck())
            e->ExceptionClear();
        if (attached)
            g_vm->DetachCurrentThread();
    }
    Env(const Env&) = delete;
    Env& operator=(const Env&) = delete;
    explicit operator bool() const { return e && g_class; }

    jstring text(const Str& s) const
    {
        std::u16string w = toUtf16(s);
        const jstring r = e->NewString(reinterpret_cast<const jchar*>(w.data()), static_cast<jsize>(w.size()));
        std::fill(w.begin(), w.end(), u'\0');
        return r;
    }
    template <class... A> bool call(const char* name, const char* signature, A... a) const
    {
        if (!*this)
            return false;
        const jmethodID m = e->GetStaticMethodID(g_class, name, signature);
        if (!m)
            return false;
        e->CallStaticVoidMethod(g_class, m, a...);
        return !e->ExceptionCheck();
    }
};

Str fromJava(JNIEnv* e, jstring s)
{
    if (!s)
        return {};
    const jsize n = e->GetStringLength(s);
    std::u16string w(static_cast<std::size_t>(n), u'\0');
    e->GetStringRegion(s, 0, n, reinterpret_cast<jchar*>(w.data()));
    Str r = fromUtf16(w.data(), w.size());
    std::fill(w.begin(), w.end(), u'\0');
    return r;
}

bool push(const Snapshot& s, int what)
{
    const Env j;
    if (!j)
        return false;
    const jstring text = j.text(s.text);
    const jintArray options = j.e->NewIntArray(OptionCount);
    j.e->SetIntArrayRegion(options, 0, OptionCount, s.option);
    const bool ok = j.call("update", "(ILjava/lang/String;II[II)V", static_cast<jint>(what), text, static_cast<jint>(toUtf16Index(s.text, s.anchor)), static_cast<jint>(toUtf16Index(s.text, s.caret)), options,
                           static_cast<jint>(++g_sent));
    j.e->DeleteLocalRef(text);
    j.e->DeleteLocalRef(options);
    return ok;
}

} // namespace

#define JAVA(type, name) extern "C" JNIEXPORT type JNICALL Java_com_gamemaker_ExtensionCore_ExtBridge_GMTextInputView_##name

JAVA(void, nativeStart)(JNIEnv* e, jclass, jclass self)
{
    e->GetJavaVM(&g_vm);
    if (!g_class)
        g_class = static_cast<jclass>(e->NewGlobalRef(self));
}

JAVA(void, nativeMirror)(JNIEnv* e, jclass, jstring text, jint anchor, jint caret, jint from, jint to, jint seq)
{
    if (seq != g_sent)
        return; // a newer text of the game is on its way there
    Str s = fromJava(e, text);
    const auto at = [&](jint i) { return fromUtf16Index(s, i); };
    // strict: Android's keyboards compose every word, so the limit holds for that too
    mirror(s, at(anchor), at(caret), at(from), at(to), true);
    wipe(s);
}

JAVA(jboolean, nativeKey)(JNIEnv*, jclass, jint key, jint modifiers)
{
    Cmd cmd = Cmd::Left;
    bool extend = false;
    if (!commandFor(key, modifiers, false, cmd, extend))
        return JNI_FALSE;
    hardCommand(cmd, extend);
    return JNI_TRUE;
}

JAVA(void, nativeCommand)(JNIEnv*, jclass, jint command) { hardCommand(static_cast<Cmd>(command), false); }

JAVA(void, nativeTyped)(JNIEnv* e, jclass, jstring text)
{
    Str s = fromJava(e, text);
    typed(s);
    wipe(s);
}

JAVA(void, nativeKeyboard)(JNIEnv*, jclass, jboolean visible, jfloat height) { keyboardChanged(visible == JNI_TRUE, static_cast<double>(height)); }

namespace gmtextinput::platform
{

int focus(const Snapshot& s)
{
    if (!push(s, 7))
        return Failed;
    moved();
    return Ok;
}

void blur()
{
    ++g_sent;
    Env().call("leave", "()V");
}

void changed(const Snapshot& s, unsigned dirty)
{
    const int what = (dirty & (kText | kSelection | kComposition | kForce) ? 1 : 0) | (dirty & kOptions ? 2 : 0);
    if (what)
        push(s, what);
}

void moved()
{
    Snapshot s;
    if (!snapshot(s))
        return;
    wipe(s.text);
    const int at = s.composing ? s.compStart : s.caret;
    const Rect c = windowRect(at, at);
    const auto f = [](double v) { return static_cast<jdouble>(v); }; // floats travel as doubles through "..."
    Env().call("place", "(FFFFFFFFF)V", f(s.place.x), f(s.place.y), f(s.place.w), f(s.place.h), f(c.x), f(c.y), f(c.h), f(s.windowW), f(s.windowH));
}

void cancelComposition(bool)
{
    Snapshot s;
    if (snapshot(s))
        push(s, 1);
    wipe(s.text);
}

int copy(const Str& text)
{
    const Env j;
    return j && j.call("copy", "(Ljava/lang/String;Z)V", j.text(text), static_cast<jint>(JNI_FALSE)) ? Ok : Failed;
}

int paste() { return Env().call("paste", "()V") ? Ok : Failed; }
int showKeyboard(bool show) { return Env().call("keyboard", "(Z)V", static_cast<jint>(show)) ? Ok : Failed; }
int emojiPicker() { return NotSupported; } // the keyboard has its own

void info(Info& out)
{
    out.backend = "InputConnection";
    out.composes = out.blocksKeys = out.virtualKeyboard = out.autofill = true;
    const Env j;
    if (!j)
        return;
    if (const jmethodID m = j.e->GetStaticMethodID(g_class, "method", "()Ljava/lang/String;"))
        if (const auto s = static_cast<jstring>(j.e->CallStaticObjectMethod(g_class, m)); s && !j.e->ExceptionCheck())
            out.method = toUtf8(fromJava(j.e, s));
}

int simulateText(const Str& text)
{
    const Env j;
    return j && j.call("testText", "(Ljava/lang/String;)V", j.text(text)) ? Ok : Failed;
}

int simulateCompose(const Str& text, int caret, const std::vector<Clause>&, bool commit) // keyboards tell no clauses
{
    const Env j;
    return j && j.call("testCompose", "(Ljava/lang/String;IZ)V", j.text(text), static_cast<jint>(toUtf16Index(text, caret)), static_cast<jint>(commit)) ? Ok : Failed;
}

int simulateKey(int key, int modifiers)
{
    struct Entry
    {
        int key, code;
    };
    static const Entry entries[] = {{KeyBack, 67}, {KeyTab, 61}, {KeyEnter, 66}, {KeyEscape, 111}, {KeyPageUp, 92}, {KeyPageDown, 93}, {KeyEnd, 123}, {KeyHome, 122}, {KeyLeft, 21}, {KeyUp, 19},
                                    {KeyRight, 22}, {KeyDown, 20}, {KeyInsert, 124}, {KeyDelete, 112}};
    int code = key >= 'A' && key <= 'Z' ? 29 + key - 'A' : 0;
    for (const Entry& e : entries)
        if (e.key == key)
            code = e.code;
    if (!code)
        return InvalidArgument;
    const int meta = (modifiers & kShift ? 0x41 : 0) | (modifiers & kCtrl ? 0x3000 : 0) | (modifiers & kAlt ? 0x12 : 0) | (modifiers & kCmd ? 0x30000 : 0);
    return Env().call("testKey", "(II)V", static_cast<jint>(code), static_cast<jint>(meta)) ? Ok : Failed;
}

void shutdown() { blur(); }

}
#endif
