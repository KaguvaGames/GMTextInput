// Windows: the game's window is subclassed, letters come as WM_CHAR and composed text through IMM32.
//
// Why IMM32 and not the Text Services Framework: every input method of today is a TSF service, and Windows hands what they do to
// IMM32 windows by itself (CUAS). That gives the composition, its clauses, the caret in it, reconversion and a place for the list
// of candidates with a few window messages. TSF's own way needs a text store (ITextStoreACP) that must answer for any part of the
// document at any time, for nothing more that a game would see.
#if defined(_WIN32)
#include "ti_keys.h"

#include <windows.h>

#include <imm.h>

#include <algorithm>
#include <atomic>
#include <cmath>

#ifndef IACF_DEFAULT
#define IACF_DEFAULT 0x0010
#endif
#pragma comment(lib, "imm32.lib")
#pragma comment(lib, "user32.lib")

namespace gmtextinput::platform
{

namespace
{

HWND g_window = nullptr;
WNDPROC g_before = nullptr;
bool g_active = false, g_secret = false, g_hadContext = false, g_quiet = false, g_caret = false;
wchar_t g_high = 0;
int g_testModifiers = 0;
const UINT kRun = RegisterWindowMessageW(L"GMTextInput.Run");

BOOL CALLBACK findWindow(HWND w, LPARAM out)
{
    DWORD process = 0;
    GetWindowThreadProcessId(w, &process);
    if (process != GetCurrentProcessId() || !IsWindowVisible(w) || GetWindow(w, GW_OWNER))
        return TRUE;
    wchar_t name[64] = {};
    GetClassNameW(w, name, 64);
    const bool games = wcsncmp(name, L"YYGameMaker", 11) == 0;
    auto* best = reinterpret_cast<HWND*>(out);
    if (games || !*best)
        *best = w;
    return !games;
}

std::u16string wide(const wchar_t* s, std::size_t n) { return std::u16string(reinterpret_cast<const char16_t*>(s), n); }
Str fromWide(const std::wstring& s) { return fromUtf16(reinterpret_cast<const char16_t*>(s.data()), s.size()); }

std::wstring imeString(HIMC c, DWORD what)
{
    const LONG bytes = ImmGetCompositionStringW(c, what, nullptr, 0);
    std::wstring s(bytes > 0 ? static_cast<std::size_t>(bytes) / 2 : 0, L'\0');
    if (!s.empty())
        ImmGetCompositionStringW(c, what, s.data(), static_cast<DWORD>(bytes));
    return s;
}

struct Context
{
    HWND w;
    HIMC c;
    explicit Context(HWND window) : w(window), c(ImmGetContext(window)) {}
    ~Context()
    {
        if (c)
            ImmReleaseContext(w, c);
    }
};

// Window pixels of GameMaker -> pixels of the client area
RECT caretRect(int from, int to)
{
    Snapshot s;
    RECT client = {};
    GetClientRect(g_window, &client);
    if (!snapshot(s))
        return {};
    wipe(s.text);
    const double sx = s.windowW > 0 ? client.right / s.windowW : 1, sy = s.windowH > 0 ? client.bottom / s.windowH : 1;
    const Rect r = windowRect(from < 0 ? s.caret : from, from < 0 ? s.caret : to);
    return {static_cast<LONG>(std::lround(r.x * sx)), static_cast<LONG>(std::lround(r.y * sy)), static_cast<LONG>(std::lround((r.x + r.w) * sx)), static_cast<LONG>(std::lround((r.y + r.h) * sy))};
}

// The list of candidates goes below the composition, the emoji panel and screen magnifiers follow the system's (invisible) caret
void placeCandidates()
{
    if (!g_active || !g_window)
        return;
    const RECT r = caretRect(-1, -1);
    if (g_caret)
        SetCaretPos(r.left, r.top);
    const Context context(g_window);
    if (!context.c)
        return;
    Snapshot s;
    if (!snapshot(s))
        return;
    wipe(s.text);
    const RECT whole = s.composing ? caretRect(s.compStart, s.compStart + std::max(1, s.compLength)) : r;
    CANDIDATEFORM f = {};
    f.dwStyle = CFS_EXCLUDE;
    f.ptCurrentPos = {whole.left, whole.bottom};
    f.rcArea = whole;
    ImmSetCandidateWindow(context.c, &f);
    COMPOSITIONFORM p = {};
    p.dwStyle = CFS_POINT;
    p.ptCurrentPos = {r.left, r.top};
    ImmSetCompositionWindow(context.c, &p);
}

// What an input method says, and the tests
void composition(const std::wstring* result, const std::wstring* text, const std::vector<BYTE>& attributes, int cursor)
{
    if (result)
        typed(fromWide(*result));
    if (!text)
        return;
    const Str s = fromWide(*text);
    std::vector<Clause> clauses;
    if (attributes.size() == text->size())
        for (std::size_t i = 0; i < attributes.size();)
        {
            std::size_t e = i;
            while (e < attributes.size() && attributes[e] == attributes[i])
                e++;
            const BYTE a = attributes[i];
            const auto style = a == ATTR_TARGET_CONVERTED || a == ATTR_TARGET_NOTCONVERTED ? ClauseStyle::Target : a == ATTR_CONVERTED || a == ATTR_FIXEDCONVERTED ? ClauseStyle::Converted : ClauseStyle::Typed;
            const int from = fromUtf16Index(s, static_cast<int>(i)), to = fromUtf16Index(s, static_cast<int>(e));
            clauses.push_back({from, to - from, style});
            i = e;
        }
    compose(s, fromUtf16Index(s, cursor), clauses);
}

void readComposition(LPARAM what)
{
    const Context context(g_window);
    if (!context.c)
        return;
    std::wstring result, text;
    std::vector<BYTE> attributes;
    int cursor = 0;
    const bool hasResult = (what & GCS_RESULTSTR) != 0, hasText = (what & GCS_COMPSTR) != 0 || what == 0;
    if (hasResult)
        result = imeString(context.c, GCS_RESULTSTR);
    if (hasText)
    {
        text = imeString(context.c, GCS_COMPSTR);
        const LONG n = ImmGetCompositionStringW(context.c, GCS_COMPATTR, nullptr, 0);
        attributes.resize(n > 0 ? static_cast<std::size_t>(n) : 0);
        if (n > 0)
            ImmGetCompositionStringW(context.c, GCS_COMPATTR, attributes.data(), static_cast<DWORD>(n));
        cursor = static_cast<int>(static_cast<short>(LOWORD(ImmGetCompositionStringW(context.c, GCS_CURSORPOS, nullptr, 0))));
        if (what != 0 && !(what & GCS_CURSORPOS))
            cursor = static_cast<int>(text.size());
    }
    composition(hasResult ? &result : nullptr, hasText ? &text : nullptr, attributes, std::max(0, cursor));
    placeCandidates();
}

// The paragraph around the caret, for input methods that choose words by what stands before (and to convert again)
LRESULT reconvert(RECONVERTSTRING* r, bool select)
{
    Snapshot s;
    if (!snapshot(s) || s.option[Password])
        return 0;
    int from = std::min(s.anchor, s.caret), to = std::max(s.anchor, s.caret);
    int a = from, b = to;
    while (a > 0 && from - a < 200 && s.text[static_cast<std::size_t>(a - 1)] != '\n')
        a--;
    while (b < static_cast<int>(s.text.size()) && b - to < 200 && s.text[static_cast<std::size_t>(b)] != '\n')
        b++;
    Str part = s.text.substr(static_cast<std::size_t>(a), static_cast<std::size_t>(b - a));
    wipe(s.text);
    const std::u16string w = toUtf16(part);
    const DWORD size = static_cast<DWORD>(sizeof(RECONVERTSTRING) + (w.size() + 1) * 2);
    if (!r)
        return static_cast<LRESULT>(size);
    if (r->dwSize < size)
        return 0;
    const DWORD start = static_cast<DWORD>(toUtf16Index(part, from - a)), end = static_cast<DWORD>(toUtf16Index(part, to - a));
    r->dwVersion = 0;
    r->dwStrLen = static_cast<DWORD>(w.size());
    r->dwStrOffset = sizeof(RECONVERTSTRING);
    r->dwCompStrLen = r->dwTargetStrLen = select ? end - start : 0;
    r->dwCompStrOffset = r->dwTargetStrOffset = start * 2;
    CopyMemory(reinterpret_cast<BYTE*>(r) + sizeof(RECONVERTSTRING), w.c_str(), (w.size() + 1) * 2);
    return static_cast<LRESULT>(size);
}

LRESULT imeRequest(HWND w, WPARAM what, LPARAM l, bool& handled)
{
    handled = true;
    switch (what)
    {
    case IMR_QUERYCHARPOSITION:
    {
        auto* p = reinterpret_cast<IMECHARPOSITION*>(l);
        Snapshot s;
        if (!p || !snapshot(s))
            return 0;
        int index = s.caret;
        if (s.composing)
        {
            Str c = s.text.substr(static_cast<std::size_t>(s.compStart), static_cast<std::size_t>(s.compLength));
            index = s.compStart + fromUtf16Index(c, static_cast<int>(p->dwCharPos));
            wipe(c);
        }
        wipe(s.text);
        RECT r = caretRect(index, index), area = {};
        POINT at = {r.left, r.top};
        ClientToScreen(w, &at);
        GetClientRect(w, &area);
        MapWindowPoints(w, nullptr, reinterpret_cast<POINT*>(&area), 2);
        p->pt = at;
        p->cLineHeight = static_cast<UINT>(std::max<LONG>(1, r.bottom - r.top));
        p->rcDocument = area;
        return 1;
    }
    case IMR_RECONVERTSTRING: return reconvert(reinterpret_cast<RECONVERTSTRING*>(l), true);
    case IMR_DOCUMENTFEED: return reconvert(reinterpret_cast<RECONVERTSTRING*>(l), false);
    case IMR_CONFIRMRECONVERTSTRING: return 1;
    default: handled = false; return 0;
    }
}

int modifiers()
{
    if (g_testModifiers)
        return g_testModifiers;
    const auto down = [](int key) { return (GetKeyState(key) & 0x8000) != 0; };
    return (down(VK_SHIFT) ? kShift : 0) | (down(VK_CONTROL) ? kCtrl : 0) | (down(VK_MENU) ? kAlt : 0) | (down(VK_LWIN) || down(VK_RWIN) ? kCmd : 0);
}

// Keys that the game still hears while a field has the focus
bool passes(WPARAM key)
{
    return key == VK_SHIFT || key == VK_CONTROL || key == VK_MENU || key == VK_LSHIFT || key == VK_RSHIFT || key == VK_LCONTROL || key == VK_RCONTROL
        || (key >= VK_F1 && key <= VK_F24) || key == VK_LWIN || key == VK_RWIN || key == VK_CAPITAL || (key >= VK_VOLUME_MUTE && key <= VK_MEDIA_PLAY_PAUSE);
}

LRESULT CALLBACK procedure(HWND w, UINT m, WPARAM a, LPARAM l)
{
    if (m == kRun && m)
    {
        (*reinterpret_cast<std::function<void()>*>(l))();
        return 0;
    }
    const WNDPROC next = g_before ? g_before : DefWindowProcW;
    if (m == WM_NCDESTROY)
    {
        SetWindowLongPtrW(w, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(next));
        g_window = nullptr;
        g_active = false;
        return CallWindowProcW(next, w, m, a, l);
    }
    if (!g_active)
        return CallWindowProcW(next, w, m, a, l);
    switch (m)
    {
    case WM_KEYDOWN:
    {
        if (a == VK_PROCESSKEY || a == VK_PACKET) // the input method's, or a whole letter that comes as WM_CHAR
            return 0;
        Cmd cmd = Cmd::Left;
        bool extend = false;
        if (commandFor(static_cast<int>(a), modifiers(), false, cmd, extend))
        {
            hardCommand(cmd, extend);
            return 0;
        }
        return passes(a) ? CallWindowProcW(next, w, m, a, l) : 0;
    }
    case WM_CHAR:
    {
        const auto c = static_cast<wchar_t>(a);
        if (IS_HIGH_SURROGATE(c))
        {
            g_high = c;
            return 0;
        }
        std::wstring s;
        if (IS_LOW_SURROGATE(c))
        {
            if (!g_high)
                return 0;
            s = {g_high, c};
        }
        else if (c >= 32 && c != 127) // Enter, Tab, Ctrl+A... were keys already
            s = {c};
        g_high = 0;
        for (WORD i = LOWORD(l) > 1 && !s.empty() ? LOWORD(l) : static_cast<WORD>(1); i > 0 && !s.empty(); i--)
            typed(fromWide(s));
        return 0;
    }
    case WM_UNICHAR:
        if (a == UNICODE_NOCHAR)
            return TRUE;
        if (a >= 32 && a < 0x110000)
            typed(Str(1, static_cast<char32_t>(a)));
        return 0;
    case WM_DEADCHAR: return 0; // Windows keeps the accent, and sends the finished letter

    case WM_IME_SETCONTEXT: return DefWindowProcW(w, m, a, l & ~static_cast<LPARAM>(ISC_SHOWUICOMPOSITIONWINDOW)); // the game draws it
    case WM_IME_STARTCOMPOSITION: placeCandidates(); return 0;
    case WM_IME_COMPOSITION:
        if (!g_quiet)
            readComposition(l);
        return 0;
    case WM_IME_ENDCOMPOSITION:
        if (!g_quiet)
            composeEnd(false); // what was chosen has come before; what is left was thrown away
        return 0;
    case WM_IME_CHAR: return 0;
    case WM_IME_REQUEST:
    {
        bool handled = false;
        const LRESULT r = imeRequest(w, a, l, handled);
        return handled ? r : DefWindowProcW(w, m, a, l);
    }
    case WM_IME_NOTIFY:
        if (a == IMN_OPENCANDIDATE || a == IMN_CHANGECANDIDATE)
            placeCandidates();
        return DefWindowProcW(w, m, a, l);
    case WM_SETFOCUS:
        CreateCaret(w, nullptr, 1, 16);
        g_caret = true;
        break;
    case WM_KILLFOCUS:
        if (g_caret)
            DestroyCaret();
        g_caret = false;
        break;
    default: break;
    }
    return CallWindowProcW(next, w, m, a, l);
}

bool attach()
{
    if (g_window && IsWindow(g_window))
        return true;
    HWND w = nullptr;
    EnumWindows(findWindow, reinterpret_cast<LPARAM>(&w));
    if (!w)
        return false;
    g_window = w;
    g_before = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(w, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(procedure)));
    return g_before != nullptr;
}

// IMM32 only works on the window's own thread
void onWindow(std::function<void()> f)
{
    if (g_window)
        SendMessageW(g_window, kRun, 0, reinterpret_cast<LPARAM>(&f));
}

// What is asked for, for the touch keyboard and for input methods that learn
void setScope(const Snapshot& s)
{
    using Set = HRESULT(WINAPI*)(HWND, int);
    static const auto set = [] {
        HMODULE m = LoadLibraryExW(L"msctf.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        return m ? reinterpret_cast<Set>(reinterpret_cast<void*>(GetProcAddress(m, "SetInputScope"))) : nullptr;
    }();
    if (!set)
        return;
    enum { IsDefault = 0, IsUrl = 1, IsEmail = 5, IsDigits = 28, IsNumber = 29, IsPassword = 31, IsPhone = 32, IsAscii = 40, IsSearch = 50, IsPrivate = 61 };
    int scope = IsDefault;
    switch (static_cast<KeyboardKind>(s.option[Keyboard]))
    {
    case KeyboardKind::Email: scope = IsEmail; break;
    case KeyboardKind::Url: scope = IsUrl; break;
    case KeyboardKind::Number: scope = IsDigits; break;
    case KeyboardKind::Decimal: scope = IsNumber; break;
    case KeyboardKind::Phone: scope = IsPhone; break;
    case KeyboardKind::Search: scope = IsSearch; break;
    default: break;
    }
    if (s.option[NoLearning])
        scope = IsPrivate;
    if (s.option[Password])
        scope = IsPassword;
    set(g_window, scope);
}

void useIme(const Snapshot& s)
{
    g_secret = s.option[Password] != 0;
    if (g_secret || s.option[ReadOnly])
        ImmAssociateContext(g_window, nullptr);
    else
        ImmAssociateContextEx(g_window, nullptr, IACF_DEFAULT);
    setScope(s);
}

bool openClipboard()
{
    for (int i = 0; i < 20; i++) // another program may be reading it
    {
        if (OpenClipboard(g_window))
            return true;
        Sleep(5);
    }
    return false;
}

} // namespace

int focus(const Snapshot& s)
{
    if (!attach())
        return Failed;
    onWindow([&] {
        if (!g_active)
        {
            const Context context(g_window);
            g_hadContext = context.c != nullptr;
        }
        g_active = true;
        g_high = 0;
        useIme(s);
        if (GetFocus() == g_window)
        {
            CreateCaret(g_window, nullptr, 1, 16);
            g_caret = true;
        }
        placeCandidates();
    });
    return Ok;
}

void blur()
{
    onWindow([] {
        g_active = false;
        if (g_caret)
            DestroyCaret();
        g_caret = false;
        if (g_hadContext)
            ImmAssociateContextEx(g_window, nullptr, IACF_DEFAULT);
        else
            ImmAssociateContext(g_window, nullptr);
    });
}

void changed(const Snapshot& s, unsigned dirty)
{
    if (dirty & kOptions)
        onWindow([&] {
            if (g_active)
                useIme(s);
        });
}

void moved() { onWindow(placeCandidates); }

void cancelComposition(bool)
{
    // the core has kept or dropped the text: the input method only has to forget it
    onWindow([] {
        const Context context(g_window);
        if (!context.c)
            return;
        g_quiet = true;
        ImmNotifyIME(context.c, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
        g_quiet = false;
    });
}

int copy(const Str& text)
{
    // Windows' programs expect \r\n
    Str lines;
    for (char32_t c : text)
    {
        if (c == '\n')
            lines += U'\r';
        lines += c;
    }
    const std::u16string w = toUtf16(lines);
    if (!openClipboard())
        return Failed;
    bool ok = false;
    EmptyClipboard();
    if (HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (w.size() + 1) * 2))
    {
        if (void* p = GlobalLock(memory))
        {
            CopyMemory(p, w.c_str(), (w.size() + 1) * 2);
            GlobalUnlock(memory);
            ok = SetClipboardData(CF_UNICODETEXT, memory) != nullptr;
        }
        if (!ok)
            GlobalFree(memory);
    }
    CloseClipboard();
    return ok ? Ok : Failed;
}

int paste()
{
    if (!openClipboard())
        return Failed;
    Str s;
    if (HANDLE memory = GetClipboardData(CF_UNICODETEXT))
        if (const auto* p = static_cast<const wchar_t*>(GlobalLock(memory)))
        {
            s = fromUtf16(reinterpret_cast<const char16_t*>(p), wcsnlen(p, GlobalSize(memory) / 2));
            GlobalUnlock(memory);
        }
    CloseClipboard();
    if (!s.empty())
        typed(s);
    return Ok;
}

int showKeyboard(bool) { return NotSupported; }

// The panel of Windows+period
int emojiPicker()
{
    if (GetForegroundWindow() != g_window)
        return Failed;
    INPUT i[4] = {};
    const WORD keys[] = {VK_LWIN, VK_OEM_PERIOD, VK_OEM_PERIOD, VK_LWIN};
    for (int k = 0; k < 4; k++)
    {
        i[k].type = INPUT_KEYBOARD;
        i[k].ki.wVk = keys[k];
        i[k].ki.dwFlags = k > 1 ? KEYEVENTF_KEYUP : 0;
    }
    return SendInput(4, i, sizeof(INPUT)) == 4 ? Ok : Failed;
}

void info(Info& out)
{
    out.backend = "IMM32";
    out.composes = out.blocksKeys = out.emojiPicker = true;
    attach();
    const HKL layout = GetKeyboardLayout(g_window ? GetWindowThreadProcessId(g_window, nullptr) : 0);
    wchar_t name[LOCALE_NAME_MAX_LENGTH] = {}, shown[128] = {};
    if (LCIDToLocaleName(MAKELCID(LOWORD(reinterpret_cast<ULONG_PTR>(layout)), SORT_DEFAULT), name, LOCALE_NAME_MAX_LENGTH, 0)
        && GetLocaleInfoEx(name, LOCALE_SENGLISHDISPLAYNAME, shown, 128))
        out.method = toUtf8(fromWide(shown));
}

int simulateText(const Str& text)
{
    if (!g_window)
        return Failed;
    for (const char16_t c : toUtf16(text))
        SendMessageW(g_window, WM_CHAR, c, 1);
    return Ok;
}

int simulateCompose(const Str& text, int caret, const std::vector<Clause>& clauses, bool commit)
{
    if (!g_window)
        return Failed;
    onWindow([&] {
        const std::u16string u = toUtf16(text);
        const std::wstring w(reinterpret_cast<const wchar_t*>(u.data()), u.size()), nothing;
        if (commit)
        {
            composition(&w, &nothing, {}, 0);
            return;
        }
        std::vector<BYTE> attributes(w.size(), ATTR_INPUT);
        for (const Clause& c : clauses)
            for (int i = toUtf16Index(text, c.start); i < toUtf16Index(text, c.start + c.length); i++)
                attributes[static_cast<std::size_t>(i)] = c.style == ClauseStyle::Target ? ATTR_TARGET_CONVERTED : c.style == ClauseStyle::Converted ? ATTR_CONVERTED : ATTR_INPUT;
        composition(nullptr, &w, attributes, toUtf16Index(text, caret));
    });
    return Ok;
}

int simulateKey(int key, int mods)
{
    if (!g_window)
        return Failed;
    onWindow([&] {
        g_testModifiers = mods | 0x100; // not the real ones
        SendMessageW(g_window, WM_KEYDOWN, static_cast<WPARAM>(key), 1);
        g_testModifiers = 0;
    });
    return Ok;
}

void shutdown()
{
    if (!g_window || !IsWindow(g_window))
        return;
    // only when nobody else has put itself in front of us since
    onWindow([] {
        if (reinterpret_cast<WNDPROC>(GetWindowLongPtrW(g_window, GWLP_WNDPROC)) == procedure)
        {
            SetWindowLongPtrW(g_window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_before));
            g_window = nullptr;
        }
    });
}

}
#endif
