// Linux: X11's input methods (XIM), which IBus, fcitx and the compose key all speak. GameMaker's runner is an X11 program (on a Wayland
// desktop through XWayland) and keeps its own connection to itself, so this file opens a second one, with a thread that reads the keys of
// the game's window. X gives a key to everyone who asked for it: the runner sees them too, and can't be stopped from that (blocksKeys).
#if defined(__linux__) && !defined(__ANDROID__)
#include "ti_keys.h"

#include <X11/XKBlib.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#undef None
#undef Success
#include <atomic>
#include <clocale>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <sys/uio.h>
#include <thread>
#include <unistd.h>
#include <xcb/xcb.h>
#include <xcb/xcbext.h>

#include <algorithm>

namespace gmtextinput::platform
{

namespace
{

std::recursive_mutex g_mutex; // every use of the connection; the core's lock is never held when it is taken
Display* g_display = nullptr;
Window g_root = 0, g_window = 0, g_own = 0; // g_own: for the clipboard
std::thread g_thread;
std::atomic<bool> g_run{false};
int g_wake[2] = {-1, -1};
XErrorHandler g_before = nullptr;

// The player's input method, and one without any, which still knows dead keys and the compose key: for passwords
struct Method
{
    XIM im = nullptr;
    XIC ic = nullptr;
    bool composes = false;
} g_method, g_plain;
std::string g_name; // of the player's: "ibus"
bool g_active = false, g_quiet = false, g_triedMethod = false;
Snapshot g_options; // without the text

Str g_preedit;
int g_preeditCaret = 0;
bool g_echo = false;              // the finished text is still shown as a composition
std::atomic<bool> g_moved{false}; // the candidates must follow
std::vector<XIMFeedback> g_feedback;

Str g_copied;
int g_pasteFor = 0;
bool g_incoming = false; // a clipboard that comes in pieces
std::string g_pieces;

int onError(Display* d, XErrorEvent* e)
{
    // one handler per process: the runner's own errors go where they went before
    return d == g_display ? 0 : g_before ? g_before(d, e) : 0;
}

Atom atom(const char* name) { return XInternAtom(g_display, name, False); }
void wake()
{
    if (g_wake[1] >= 0 && write(g_wake[1], "x", 1) < 0)
        return;
}

std::vector<unsigned long> property(Window w, Atom name, Atom type)
{
    std::vector<unsigned long> out;
    Atom actual = 0;
    int format = 0;
    unsigned long n = 0, left = 0;
    unsigned char* data = nullptr;
    if (XGetWindowProperty(g_display, w, name, 0, 4096, False, type, &actual, &format, &n, &left, &data) == 0 && data && format == 32)
        out.assign(reinterpret_cast<unsigned long*>(data), reinterpret_cast<unsigned long*>(data) + n);
    if (data)
        XFree(data);
    return out;
}

// Which process a window belongs to, from the X server (X-Resource 1.2): GameMaker's runner doesn't write it on its window. Through
// libxcb, which libX11 brings along
long ownerOf(xcb_connection_t* c, Window w)
{
    static xcb_extension_t extension = {"X-Resource", 0};
    const xcb_query_extension_reply_t* e = xcb_get_extension_data(c, &extension);
    if (!e || !e->present)
        return 0;
    struct
    {
        std::uint8_t major, minor;
        std::uint16_t length;
        std::uint32_t count, client, mask;
    } request{};
    request.count = 1;
    request.client = static_cast<std::uint32_t>(w);
    request.mask = 2; // the process
    iovec parts[4]{}; // libxcb uses the first two itself
    parts[2].iov_base = &request;
    parts[2].iov_len = sizeof(request);
    xcb_protocol_request_t protocol{};
    protocol.count = 1;
    protocol.ext = &extension;
    protocol.opcode = 4;
    const unsigned sequence = xcb_send_request(c, XCB_REQUEST_CHECKED, parts + 2, &protocol);
    xcb_generic_error_t* error = nullptr;
    auto* r = static_cast<std::uint32_t*>(xcb_wait_for_reply(c, sequence, &error));
    std::free(error);
    if (!r)
        return 0;
    const long pid = r[2] >= 1 && r[1] >= 4 && (r[9] & 2) && r[10] >= 4 ? static_cast<long>(r[11]) : 0;
    std::free(r);
    return pid;
}

Window findWindow()
{
    const long pid = getpid();
    xcb_connection_t* c = xcb_connect(nullptr, nullptr);
    const auto mine = [&](Window w) {
        const auto p = property(w, atom("_NET_WM_PID"), XA_CARDINAL);
        return (p.empty() ? xcb_connection_has_error(c) ? 0 : ownerOf(c, w) : static_cast<long>(p[0])) == pid;
    };
    Window best = 0;
    for (unsigned long w : property(g_root, atom("_NET_CLIENT_LIST"), XA_WINDOW))
        if (w != g_own && mine(w))
            best = w;
    if (!best) // no window manager, as on a TV box: the window with the keyboard
    {
        Window w = 0;
        int revert = 0;
        XGetInputFocus(g_display, &w, &revert);
        if (w > 1 && w != g_root && w != g_own && mine(w))
            best = w;
    }
    xcb_disconnect(c);
    return best;
}

// ---------------------------------------------------------------------------------------------------------------------
// Composition
// ---------------------------------------------------------------------------------------------------------------------

void showPreedit(int caret)
{
    if (g_quiet)
        return;
    g_preeditCaret = caret;
    std::vector<Clause> clauses;
    const bool chosen = std::any_of(g_feedback.begin(), g_feedback.end(), [](XIMFeedback f) { return (f & (XIMReverse | XIMPrimary)) != 0; });
    for (std::size_t i = 0; i < g_feedback.size(); i++)
    {
        const XIMFeedback f = g_feedback[i];
        const ClauseStyle style = f & (XIMReverse | XIMPrimary) ? ClauseStyle::Target : chosen || f & (XIMHighlight | XIMSecondary) ? ClauseStyle::Converted : ClauseStyle::Typed;
        if (clauses.empty() || f != g_feedback[i - 1])
            clauses.push_back({static_cast<int>(i), 1, style});
        else
            clauses.back().length++;
    }
    compose(g_preedit, std::clamp(caret, 0, static_cast<int>(g_preedit.size())), clauses);
}

int preeditStart(XIC, XPointer, XPointer)
{
    g_preedit.clear();
    g_feedback.clear();
    return -1; // of any length
}
void preeditDone(XIC, XPointer, XPointer)
{
    g_echo = false;
    g_preedit.clear();
    g_feedback.clear();
    if (!g_quiet)
        composeEnd(false);
}
void preeditDraw(XIC, XPointer, XPointer data)
{
    const auto* d = reinterpret_cast<XIMPreeditDrawCallbackStruct*>(data);
    if (!d)
        return;
    const auto size = static_cast<int>(g_preedit.size());
    const int first = std::clamp(d->chg_first, 0, size), length = std::clamp(d->chg_length, 0, size - first);
    const Str before = g_preedit;
    const auto from = static_cast<std::size_t>(first), count = static_cast<std::size_t>(length);
    if (!d->text || d->text->string.multi_byte)
    {
        Str s;
        if (d->text && d->text->encoding_is_wchar)
            for (const wchar_t* p = d->text->string.wide_char; *p; p++)
                s += static_cast<char32_t>(*p);
        else if (d->text)
            s = fromUtf8(d->text->string.multi_byte, std::strlen(d->text->string.multi_byte));
        g_preedit.replace(from, count, s);
        const auto at = g_feedback.begin() + first;
        g_feedback.erase(at, at + length);
        g_feedback.insert(g_feedback.begin() + first, s.size(), XIMUnderline);
    }
    if (d->text && d->text->feedback)
        for (std::size_t i = 0; i < d->text->length && from + i < g_feedback.size(); i++)
            g_feedback[from + i] = d->text->feedback[i];
    if (g_echo && g_preedit == before)
        return;
    g_echo = false;
    showPreedit(d->caret);
}
void preeditCaret(XIC, XPointer, XPointer data)
{
    auto* d = reinterpret_cast<XIMPreeditCaretCallbackStruct*>(data);
    if (d && d->direction == XIMAbsolutePosition)
        showPreedit(d->position);
}

void methodGone(XIM im, XPointer, XPointer)
{
    for (Method* m : {&g_method, &g_plain})
        if (m->im == im)
            *m = {};
    composeEnd(true);
}

bool openMethod(Method& m, const char* modifiers)
{
    // Xlib takes the language from the program's locale, which a game leaves at "C"
    const char* now = std::setlocale(LC_CTYPE, nullptr);
    const std::string before = now ? now : "C";
    const auto good = [] { return std::setlocale(LC_CTYPE, "") && MB_CUR_MAX > 1 && XSupportsLocale(); };
    if (!good() && !(std::setlocale(LC_CTYPE, "C.UTF-8") && XSupportsLocale()))
        std::setlocale(LC_CTYPE, "en_US.UTF-8");
    XSetLocaleModifiers(modifiers);
    m.im = XOpenIM(g_display, nullptr, nullptr, nullptr);
    if (m.im)
    {
        XIMCallback gone = {nullptr, methodGone};
        XSetIMValues(m.im, XNDestroyCallback, &gone, nullptr);
        XIMStyles* styles = nullptr;
        XGetIMValues(m.im, XNQueryInputStyle, &styles, nullptr);
        XIMStyle best = XIMPreeditNothing | XIMStatusNothing;
        for (int i = 0; styles && i < styles->count_styles; i++)
            for (const XIMStyle s : {XIMPreeditCallbacks | XIMStatusNothing, XIMPreeditCallbacks | XIMStatusNone})
                if (styles->supported_styles[i] == s)
                    best = s;
        if (styles)
            XFree(styles);
        if (best & XIMPreeditCallbacks)
        {
            // Xlib takes the first one as a function that returns a number
            XIMCallback start = {nullptr, reinterpret_cast<XIMProc>(reinterpret_cast<void*>(preeditStart))}, done = {nullptr, reinterpret_cast<XIMProc>(preeditDone)};
            XIMCallback draw = {nullptr, reinterpret_cast<XIMProc>(preeditDraw)}, caret = {nullptr, reinterpret_cast<XIMProc>(preeditCaret)};
            XPoint spot = {0, 0};
            XVaNestedList list = XVaCreateNestedList(0, XNPreeditStartCallback, &start, XNPreeditDoneCallback, &done, XNPreeditDrawCallback, &draw, XNPreeditCaretCallback, &caret,
                                                     XNSpotLocation, &spot, nullptr);
            m.ic = XCreateIC(m.im, XNInputStyle, best, XNClientWindow, g_window, XNFocusWindow, g_window, XNPreeditAttributes, list, nullptr);
            XFree(list);
            m.composes = m.ic != nullptr;
        }
        if (!m.ic)
            m.ic = XCreateIC(m.im, XNInputStyle, XIMPreeditNothing | XIMStatusNothing, XNClientWindow, g_window, XNFocusWindow, g_window, nullptr);
        if (!m.ic)
        {
            XCloseIM(m.im);
            m = {};
        }
    }
    std::setlocale(LC_CTYPE, before.c_str());
    return m.ic != nullptr;
}

Method& method()
{
    if (g_options.option[Password])
    {
        if (!g_plain.ic)
            openMethod(g_plain, "@im=none");
        return g_plain;
    }
    if (!g_method.ic && !g_triedMethod)
    {
        g_triedMethod = true;
        const char* e = std::getenv("XMODIFIERS");
        const char* at = e ? std::strstr(e, "@im=") : nullptr;
        g_name = at ? std::string(at + 4) : "";
        g_name = g_name.substr(0, g_name.find('@'));
        if (openMethod(g_method, ""))
            return g_method;
        g_name.clear();
    }
    if (g_method.ic)
        return g_method;
    if (!g_plain.ic)
        openMethod(g_plain, "@im=none");
    return g_plain;
}

void place()
{
    if (!g_active || !g_window)
        return;
    Method& m = method();
    Snapshot s;
    if (!m.composes || !snapshot(s))
        return;
    wipe(s.text);
    const Rect r = windowRect(s.composing ? s.compStart : s.caret, s.composing ? s.compStart : s.caret);
    XWindowAttributes a{};
    XGetWindowAttributes(g_display, g_window, &a);
    const double sx = s.windowW > 0 ? a.width / s.windowW : 1, sy = s.windowH > 0 ? a.height / s.windowH : 1;
    const auto near = [](double v) { return static_cast<short>(std::clamp(v, -32000.0, 32000.0)); };
    XPoint spot = {near(r.x * sx), near((r.y + r.h) * sy)};
    XVaNestedList list = XVaCreateNestedList(0, XNSpotLocation, &spot, nullptr);
    XSetICValues(m.ic, XNPreeditAttributes, list, nullptr);
    XFree(list);
    XFlush(g_display);
}

void useMethod()
{
    Method& m = method();
    Method& other = &m == &g_plain ? g_method : g_plain;
    if (other.ic)
        XUnsetICFocus(other.ic);
    long mask = 0;
    if (m.ic)
        XGetICValues(m.ic, XNFilterEvents, &mask, nullptr);
    XSelectInput(g_display, g_window, KeyPressMask | KeyReleaseMask | FocusChangeMask | StructureNotifyMask | mask);
    Window w = 0;
    int revert = 0;
    XGetInputFocus(g_display, &w, &revert);
    if (m.ic && w == g_window)
        XSetICFocus(m.ic);
    XFlush(g_display);
}

// ---------------------------------------------------------------------------------------------------------------------
// Keys
// ---------------------------------------------------------------------------------------------------------------------

int modifiersOf(unsigned state)
{
    return (state & ShiftMask ? kShift : 0) | (state & ControlMask ? kCtrl : 0) | (state & Mod1Mask ? kAlt : 0) | (state & Mod4Mask ? kCmd : 0);
}

int keyOf(KeySym k)
{
    switch (k)
    {
    case XK_BackSpace: return KeyBack;
    case XK_Tab: case XK_KP_Tab: case XK_ISO_Left_Tab: return KeyTab;
    case XK_Return: case XK_KP_Enter: return KeyEnter;
    case XK_Escape: return KeyEscape;
    case XK_Prior: case XK_KP_Prior: return KeyPageUp;
    case XK_Next: case XK_KP_Next: return KeyPageDown;
    case XK_End: case XK_KP_End: return KeyEnd;
    case XK_Home: case XK_KP_Home: return KeyHome;
    case XK_Left: case XK_KP_Left: return KeyLeft;
    case XK_Up: case XK_KP_Up: return KeyUp;
    case XK_Right: case XK_KP_Right: return KeyRight;
    case XK_Down: case XK_KP_Down: return KeyDown;
    case XK_Insert: case XK_KP_Insert: return KeyInsert;
    case XK_Delete: case XK_KP_Delete: return KeyDelete;
    default: return 0;
    }
}

// The letter on a key, for Ctrl+C: on a Greek or Russian keyboard the Latin one of another group, or where it is on a US keyboard
int letterOf(unsigned code)
{
    for (int group = 0; group < 4; group++)
    {
        const KeySym k = XkbKeycodeToKeysym(g_display, static_cast<KeyCode>(code), static_cast<unsigned>(group), 0);
        if (k >= XK_a && k <= XK_z)
            return static_cast<int>(k - XK_a) + 'A';
    }
    switch (code)
    {
    case 38: return 'A';
    case 54: return 'C';
    case 53: return 'X';
    case 55: return 'V';
    case 52: return 'Z';
    case 29: return 'Y';
    default: return 0;
    }
}

struct Key
{
    XKeyEvent event;
    KeySym sym = 0;
    Str text;
};

Key lookUp(XKeyEvent& e, XIC ic)
{
    char buffer[512];
    std::string more;
    Key k;
    k.event = e;
    int status = 0, n = 0;
    const char* text = buffer;
    if (ic)
    {
        n = Xutf8LookupString(ic, &e, buffer, sizeof(buffer), &k.sym, &status);
        if (status == XBufferOverflow)
        {
            more.resize(static_cast<std::size_t>(n) + 1);
            n = Xutf8LookupString(ic, &e, more.data(), n, &k.sym, &status);
            text = more.data();
        }
        if (status != XLookupChars && status != XLookupBoth)
            n = 0;
        if (status != XLookupKeySym && status != XLookupBoth)
            k.sym = 0;
    }
    else
        XLookupString(&e, buffer, sizeof(buffer), &k.sym, nullptr); // only for the key: its text is Latin-1
    Str all = fromUtf8(text, static_cast<std::size_t>(std::max(0, n)));
    for (char32_t c : all)
        if (c >= 32 && c != 127)
            k.text += c;
    wipe(all);
    volatile char* clean = buffer;
    for (std::size_t i = 0; i < sizeof(buffer); i++)
        clean[i] = 0;
    std::fill(more.begin(), more.end(), '\0');
    return k;
}

void pressed(Key& k)
{
    const int modifiers = modifiersOf(k.event.state);
    const bool finished = k.event.keycode == 0; // text of the input method
    if (!finished)
    {
        Cmd cmd = Cmd::Left;
        bool extend = false;
        int key = keyOf(k.sym);
        if (!key && modifiers & kCtrl)
            key = letterOf(k.event.keycode);
        if (key && commandFor(key, modifiers, false, cmd, extend))
        {
            hardCommand(cmd, extend);
            return;
        }
        if (modifiers & (kCtrl | kAlt | kCmd))
            return;
    }
    if (k.text.empty())
        return;
    if (finished && !g_preedit.empty())
    {
        // One key can end a word and begin the next (Korean). Xlib shows the new composition first and hands the finished word over
        // after it: the word belongs in front
        if (k.text == g_preedit)
        {
            typed(k.text); // the composition becomes text. It is drawn once more and emptied after that
            g_echo = true;
        }
        else
        {
            composeEnd(false);
            typed(k.text);
            showPreedit(g_preeditCaret);
        }
    }
    else
        typed(k.text);
    wipe(k.text);
}

// The keys that the input method has got and may give back
struct Sent
{
    Time time;
    unsigned keycode;
    int type;
};
std::vector<Sent> g_sent;

void sent(const XKeyEvent& e)
{
    if (g_sent.size() >= 32)
        g_sent.erase(g_sent.begin());
    g_sent.push_back({e.time, e.keycode, e.type});
}

bool isBack(const XEvent& e)
{
    if (e.type != KeyPress && e.type != KeyRelease)
        return false;
    if (e.xkey.keycode == 0)
        return true;
    const auto same = [&e](const Sent& s) { return s.time == e.xkey.time && s.keycode == e.xkey.keycode && s.type == e.type; };
    return std::any_of(g_sent.begin(), g_sent.end(), same);
}

// Xlib puts finished text and the keys that the input method gives back in front of its queue, and the texts on a stack of their own. With
// two of them in one wait, a word and the space behind it for example, the last one comes out first: they are read like that and used the
// other way round.
void keys(XKeyEvent& first, XIC ic)
{
    std::vector<Key> all;
    all.push_back(lookUp(first, ic));
    XEvent e;
    while (all.size() < 64 && XEventsQueued(g_display, QueuedAlready) > 0)
    {
        XPeekEvent(g_display, &e);
        if (!isBack(e))
            break;
        XNextEvent(g_display, &e);
        if (!XFilterEvent(&e, 0) && e.type == KeyPress)
            all.push_back(lookUp(e.xkey, ic));
    }
    for (auto k = all.rbegin(); k != all.rend(); ++k)
        pressed(*k);
}

// ---------------------------------------------------------------------------------------------------------------------
// The clipboard: in X it is a question to the program that has it
// ---------------------------------------------------------------------------------------------------------------------

void answer(const XSelectionRequestEvent& q)
{
    XEvent reply{};
    reply.xselection.type = SelectionNotify;
    reply.xselection.requestor = q.requestor;
    reply.xselection.selection = q.selection;
    reply.xselection.target = q.target;
    reply.xselection.time = q.time;
    const Atom where = q.property ? q.property : q.target, utf8 = atom("UTF8_STRING"), plain = atom("text/plain;charset=utf-8");
    if (q.target == atom("TARGETS"))
    {
        const Atom kinds[] = {atom("TARGETS"), utf8, plain};
        XChangeProperty(g_display, q.requestor, where, XA_ATOM, 32, PropModeReplace, reinterpret_cast<const unsigned char*>(kinds), 3);
        reply.xselection.property = where;
    }
    else if (q.target == utf8 || q.target == plain)
    {
        const std::string s = toUtf8(g_copied);
        long most = XExtendedMaxRequestSize(g_display);
        if (!most)
            most = XMaxRequestSize(g_display);
        if (static_cast<long>(s.size()) < most * 4 - 256)
        {
            XChangeProperty(g_display, q.requestor, where, q.target, 8, PropModeReplace, reinterpret_cast<const unsigned char*>(s.data()), static_cast<int>(s.size()));
            reply.xselection.property = where;
        }
    }
    XSendEvent(g_display, q.requestor, False, 0, &reply);
    XFlush(g_display);
}

// Reads what came, and removes it, which asks for the next piece
std::string take(Atom& type)
{
    std::string out;
    int format = 0;
    unsigned long n = 0, left = 1;
    for (long at = 0; left; at += static_cast<long>(n / 4))
    {
        unsigned char* data = nullptr;
        if (XGetWindowProperty(g_display, g_own, atom("GMTEXTINPUT"), at, 65536, False, AnyPropertyType, &type, &format, &n, &left, &data) != 0)
            break;
        if (data && format == 8)
            out.append(reinterpret_cast<char*>(data), n);
        if (data)
            XFree(data);
        if (format != 8 || n == 0)
            break;
    }
    XDeleteProperty(g_display, g_own, atom("GMTEXTINPUT"));
    return out;
}

void pasted(const std::string& s)
{
    if (!s.empty() && focusedField() == g_pasteFor)
        typed(fromUtf8(s));
    g_pasteFor = 0;
}

void handle(XEvent& e)
{
    const bool key = e.type == KeyPress || e.type == KeyRelease;
    if (key && !g_active)
        return;
    if (key && g_options.option[ReadOnly])
    {
        if (e.type == KeyPress)
        {
            Key k = lookUp(e.xkey, g_plain.ic);
            pressed(k);
        }
        return;
    }
    if (XFilterEvent(&e, 0))
    {
        if (key && &method() != &g_plain) // never of a password
            sent(e.xkey);
        return;
    }
    switch (e.type)
    {
    case KeyPress: keys(e.xkey, method().ic); break;
    case MappingNotify: XRefreshKeyboardMapping(&e.xmapping); break;
    case FocusIn:
        if (g_active && e.xfocus.window == g_window && method().ic)
        {
            XSetICFocus(method().ic);
            place();
        }
        break;
    case FocusOut:
        if (g_active && e.xfocus.window == g_window && method().ic)
            XUnsetICFocus(method().ic);
        break;
    case DestroyNotify:
        if (e.xdestroywindow.window == g_window)
        {
            g_window = 0;
            g_method = g_plain = {};
            g_triedMethod = false;
        }
        break;
    case SelectionRequest: answer(e.xselectionrequest); break;
    case SelectionClear:
        if (e.xselectionclear.window == g_own)
            g_copied.clear();
        break;
    case SelectionNotify:
        if (e.xselection.requestor == g_own && g_pasteFor)
        {
            if (!e.xselection.property)
            {
                if (e.xselection.target == atom("UTF8_STRING")) // an old program
                    XConvertSelection(g_display, atom("CLIPBOARD"), XA_STRING, atom("GMTEXTINPUT"), g_own, e.xselection.time);
                else
                    g_pasteFor = 0;
                break;
            }
            Atom type = 0;
            const std::string s = take(type);
            g_incoming = type == atom("INCR");
            g_pieces.clear();
            if (!g_incoming)
                pasted(s);
        }
        break;
    case PropertyNotify:
        if (g_incoming && e.xproperty.window == g_own && e.xproperty.state == PropertyNewValue && e.xproperty.atom == atom("GMTEXTINPUT"))
        {
            Atom type = 0;
            const std::string s = take(type);
            g_pieces += s;
            if (s.empty() || g_pieces.size() > 64u << 20)
            {
                g_incoming = false;
                pasted(g_pieces);
                g_pieces.clear();
            }
        }
        break;
    default: break;
    }
}

void loop()
{
    while (g_run)
    {
        pollfd p[2] = {{ConnectionNumber(g_display), POLLIN, 0}, {g_wake[0], POLLIN, 0}};
        bool waiting = false;
        {
            const std::lock_guard lock(g_mutex);
            waiting = XPending(g_display) > 0; // what a call of the game's thread has read already
        }
        if (!waiting)
            poll(p, 2, 1000);
        char drop[64];
        while (read(g_wake[0], drop, sizeof(drop)) > 0)
        {
        }
        const std::lock_guard lock(g_mutex);
        if (p[0].revents & (POLLERR | POLLHUP))
            return; // the X server is gone, and the game with it
        while (g_run && XPending(g_display) > 0)
        {
            XEvent e;
            XNextEvent(g_display, &e);
            handle(e);
        }
        if (g_moved.exchange(false))
            place();
    }
}

bool connect()
{
    if (g_display)
        return true;
    g_display = XOpenDisplay(nullptr);
    if (!g_display)
        return false;
    g_before = XSetErrorHandler(onError);
    g_root = DefaultRootWindow(g_display);
    g_own = XCreateSimpleWindow(g_display, g_root, 0, 0, 1, 1, 0, 0, 0);
    XSelectInput(g_display, g_own, PropertyChangeMask);
    if (pipe2(g_wake, O_NONBLOCK | O_CLOEXEC) != 0)
        return false;
    g_run = true;
    g_thread = std::thread(loop);
    return true;
}

bool attach()
{
    if (!connect())
        return false;
    if (!g_window)
        g_window = findWindow();
    return g_window != 0;
}

void resetMethod()
{
    if (!g_method.ic)
        return;
    g_quiet = true;
    if (char* left = Xutf8ResetIC(g_method.ic))
        XFree(left);
    g_quiet = false;
    g_preedit.clear();
    g_feedback.clear();
}

void keepOptions(const Snapshot& s)
{
    std::copy(std::begin(s.option), std::end(s.option), std::begin(g_options.option));
}

} // namespace

int focus(const Snapshot& s)
{
    const std::lock_guard lock(g_mutex);
    if (!attach())
        return Failed;
    resetMethod();
    keepOptions(s);
    g_active = true;
    useMethod();
    place();
    wake();
    return Ok;
}

void blur()
{
    const std::lock_guard lock(g_mutex);
    if (!g_active)
        return;
    resetMethod();
    g_active = false;
    for (const Method* m : {&g_method, &g_plain})
        if (m->ic)
            XUnsetICFocus(m->ic);
    if (g_window)
        XSelectInput(g_display, g_window, StructureNotifyMask);
    XFlush(g_display);
}

void changed(const Snapshot& s, unsigned dirty)
{
    if (!(dirty & kOptions))
        return;
    const std::lock_guard lock(g_mutex);
    if (!g_active || !g_window)
        return;
    keepOptions(s);
    useMethod();
}

// Not at once: this can come from inside one of the method's callbacks, and a question to it in there made IBus finish a Korean
// syllable that had just begun
void moved()
{
    g_moved = true;
    const std::lock_guard lock(g_mutex);
    wake();
}

void cancelComposition(bool)
{
    const std::lock_guard lock(g_mutex);
    resetMethod();
    wake();
}

int copy(const Str& text)
{
    const std::lock_guard lock(g_mutex);
    if (!connect())
        return Failed;
    g_copied = text;
    XSetSelectionOwner(g_display, atom("CLIPBOARD"), g_own, CurrentTime);
    const bool ok = XGetSelectionOwner(g_display, atom("CLIPBOARD")) == g_own;
    wake();
    return ok ? Ok : Failed;
}

int paste()
{
    Str own;
    {
        const std::lock_guard lock(g_mutex);
        if (!connect())
            return Failed;
        if (XGetSelectionOwner(g_display, atom("CLIPBOARD")) == g_own)
            own = g_copied;
        else
        {
            g_pasteFor = focusedField();
            g_incoming = false;
            XConvertSelection(g_display, atom("CLIPBOARD"), atom("UTF8_STRING"), atom("GMTEXTINPUT"), g_own, CurrentTime);
            XFlush(g_display);
            wake();
            return Ok; // the text comes a little later
        }
    }
    if (!own.empty())
        typed(own);
    return Ok;
}

int showKeyboard(bool) { return NotSupported; }
int emojiPicker() { return NotSupported; } // every desktop has another one; the player's own key for it works

void info(Info& out)
{
    out.backend = "XIM";
    const std::lock_guard lock(g_mutex);
    if (!attach())
        return;
    const bool secret = g_options.option[Password] != 0;
    if (!secret)
        out.composes = method().composes;
    out.method = !secret && out.composes && !g_name.empty() ? g_name : "X11 compose";
}

int simulateText(const Str& text)
{
    const std::lock_guard lock(g_mutex);
    if (!g_active)
        return Failed;
    typed(text);
    return Ok;
}

int simulateCompose(const Str& text, int caret, const std::vector<Clause>& clauses, bool commit)
{
    const std::lock_guard lock(g_mutex);
    if (!g_active)
        return Failed;
    if (commit)
    {
        // an input method empties the composition, then types
        XIMPreeditDrawCallbackStruct d{};
        d.chg_length = static_cast<int>(g_preedit.size());
        preeditDraw(nullptr, nullptr, reinterpret_cast<XPointer>(&d));
        preeditDone(nullptr, nullptr, nullptr);
        typed(text);
        return Ok;
    }
    if (g_preedit.empty())
        preeditStart(nullptr, nullptr, nullptr);
    std::string bytes = toUtf8(text);
    std::vector<XIMFeedback> feedback(text.size() + 1, XIMUnderline);
    for (const Clause& c : clauses)
        for (int i = std::max(0, c.start); i < c.start + c.length && i < static_cast<int>(text.size()); i++)
            feedback[static_cast<std::size_t>(i)] = c.style == ClauseStyle::Target ? XIMReverse : c.style == ClauseStyle::Converted ? XIMHighlight : XIMUnderline;
    XIMText t{};
    t.length = static_cast<unsigned short>(text.size());
    t.feedback = feedback.data();
    t.string.multi_byte = bytes.data();
    XIMPreeditDrawCallbackStruct d{};
    d.caret = caret;
    d.chg_length = static_cast<int>(g_preedit.size());
    d.text = &t;
    preeditDraw(nullptr, nullptr, reinterpret_cast<XPointer>(&d));
    return Ok;
}

int simulateKey(int key, int modifiers)
{
    const std::lock_guard lock(g_mutex);
    if (!g_active || !g_window)
        return Failed;
    struct Entry
    {
        int key;
        KeySym sym;
    };
    static const Entry entries[] = {{KeyBack, XK_BackSpace}, {KeyTab, XK_Tab}, {KeyEnter, XK_Return}, {KeyEscape, XK_Escape}, {KeyPageUp, XK_Prior}, {KeyPageDown, XK_Next}, {KeyEnd, XK_End},
                                    {KeyHome, XK_Home}, {KeyLeft, XK_Left}, {KeyUp, XK_Up}, {KeyRight, XK_Right}, {KeyDown, XK_Down}, {KeyInsert, XK_Insert}, {KeyDelete, XK_Delete}};
    KeySym sym = key >= 'A' && key <= 'Z' ? static_cast<KeySym>(XK_a + key - 'A') : 0;
    for (const Entry& e : entries)
        if (e.key == key)
            sym = e.sym;
    XKeyEvent e{};
    e.type = KeyPress;
    e.display = g_display;
    e.window = g_window;
    e.root = g_root;
    e.keycode = XKeysymToKeycode(g_display, sym);
    e.state = (modifiers & kShift ? ShiftMask : 0u) | (modifiers & kCtrl ? ControlMask : 0u) | (modifiers & kAlt ? Mod1Mask : 0u) | (modifiers & kCmd ? Mod4Mask : 0u);
    if (!sym || !e.keycode)
        return InvalidArgument;
    if (!g_plain.ic)
        openMethod(g_plain, "@im=none");
    Key k = lookUp(e, g_plain.ic); // not through the input method: it answers later
    pressed(k);
    return Ok;
}

void shutdown()
{
    blur();
    if (!g_display)
        return;
    g_run = false;
    wake();
    if (g_thread.joinable())
        g_thread.join();
    const std::lock_guard lock(g_mutex);
    for (Method* m : {&g_method, &g_plain})
    {
        if (m->ic)
            XDestroyIC(m->ic);
        if (m->im)
            XCloseIM(m->im);
        *m = {};
    }
    XDestroyWindow(g_display, g_own);
    XCloseDisplay(g_display);
    // the handler stays when somebody else has put one after it
    const XErrorHandler now = XSetErrorHandler(g_before);
    if (now != onError)
        XSetErrorHandler(now);
    g_display = nullptr;
    g_window = g_own = 0;
    g_triedMethod = false;
    close(g_wake[0]);
    close(g_wake[1]);
    g_wake[0] = g_wake[1] = -1;
}

}
#endif
