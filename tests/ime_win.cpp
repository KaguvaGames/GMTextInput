// Windows' real input methods against the extension's own code, without GameMaker: a window with one field, keys through SendInput, and what
// came out. The input methods are activated for this process only; ime_win.ps1 puts them in the user's list meanwhile and takes them out.
//     powershell -File tests\ime_win.ps1        (in the desktop session of somebody who is logged in)
#include "ti_core.h"

#include <windows.h>

#include <imm.h>
#include <msctf.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "imm32.lib")

using namespace gmtextinput;

static HWND g_window;
static int g_field, g_failed = 0;
static HFONT g_font;
static std::set<HWND> g_known;
constexpr int kX = 60, kY = 80, kLine = 28, kW = 900, kH = 560;

static void paint(HDC dc)
{
    RECT all = {0, 0, kW, kH};
    FillRect(dc, &all, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
    SelectObject(dc, g_font);
    SetBkMode(dc, TRANSPARENT);
    const std::u16string w = toUtf16(getText(g_field));
    TextOutW(dc, kX, kY, reinterpret_cast<const wchar_t*>(w.data()), static_cast<int>(w.size()));
    if (query(g_field, QComposing) != 0)
        for (const Clause& c : getClauses(g_field))
        {
            const int s = static_cast<int>(query(g_field, QCompStart));
            const gmtextinput::Rect r = windowRect(s + c.start, s + c.start + c.length);
            RECT line = {static_cast<LONG>(r.x) + 1, static_cast<LONG>(r.y + r.h), static_cast<LONG>(r.x + r.w) - 1, static_cast<LONG>(r.y + r.h) + (c.style == ClauseStyle::Target ? 3 : 1)};
            FillRect(dc, &line, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        }
    const int caret = static_cast<int>(query(g_field, QCaret));
    const gmtextinput::Rect r = windowRect(caret, caret);
    RECT line = {static_cast<LONG>(r.x), static_cast<LONG>(r.y), static_cast<LONG>(r.x) + 2, static_cast<LONG>(r.y + r.h)};
    FillRect(dc, &line, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
}

static LRESULT CALLBACK procedure(HWND w, UINT m, WPARAM a, LPARAM l)
{
    if (m == WM_PAINT)
    {
        PAINTSTRUCT p;
        paint(BeginPaint(w, &p));
        EndPaint(w, &p);
        return 0;
    }
    return DefWindowProcW(w, m, a, l);
}

// Widths as the window draws them, so that the places are the real ones
static void measure()
{
    const std::string missing = missingGlyphs(g_field);
    if (missing.empty())
        return;
    const Str m = fromUtf8(missing);
    HDC dc = GetDC(g_window);
    SelectObject(dc, g_font);
    std::vector<float> r;
    for (std::size_t i = 0; i + 1 < m.size(); i += 2)
    {
        const std::u16string c = toUtf16(Str(1, m[i]));
        SIZE s = {};
        GetTextExtentPoint32W(dc, reinterpret_cast<const wchar_t*>(c.data()), static_cast<int>(c.size()), &s);
        r.insert(r.end(), {static_cast<float>(m[i]), 0.0f, static_cast<float>(s.cx)});
    }
    ReleaseDC(g_window, dc);
    setGlyphs(1, r.data(), static_cast<int>(r.size() / 3));
}

static void wait(double seconds)
{
    const double end = now() + seconds;
    while (now() < end)
    {
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        measure();
        place(g_field, kX, kY, 1, 1, kW, kH);
        platform::moved();
        InvalidateRect(g_window, nullptr, FALSE);
        Sleep(10);
    }
}

static std::string state()
{
    std::string s = "'" + toUtf8(getText(g_field)) + "' caret " + std::to_string(static_cast<int>(query(g_field, QCaret)));
    if (query(g_field, QComposing) != 0)
    {
        s += ", composing " + std::to_string(static_cast<int>(query(g_field, QCompLength))) + " letters, clauses";
        for (const Clause& c : getClauses(g_field))
            s += " " + std::to_string(c.start) + "+" + std::to_string(c.length) + (c.style == ClauseStyle::Target ? "!" : "");
    }
    return s;
}

static void press(WORD key)
{
    if (GetForegroundWindow() != g_window) // never into somebody's program
    {
        std::printf("ANOTHER WINDOW IS IN FRONT: stopped\n");
        std::fflush(stdout);
        ExitProcess(3);
    }
    INPUT i[2] = {};
    i[0].type = i[1].type = INPUT_KEYBOARD;
    i[0].ki.wVk = i[1].ki.wVk = key;
    i[0].ki.wScan = i[1].ki.wScan = static_cast<WORD>(MapVirtualKeyW(key, MAPVK_VK_TO_VSC));
    i[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, i, sizeof(INPUT));
    wait(0.12);
}
static void type(const char* s)
{
    for (; *s; s++)
        press(static_cast<WORD>(*s - 'a' + 'A'));
    wait(0.5);
}

static BOOL CALLBACK listWindow(HWND w, LPARAM out)
{
    if (IsWindowVisible(w))
        reinterpret_cast<std::set<HWND>*>(out)->insert(w);
    return TRUE;
}

static void picture(const char* name)
{
    HDC screen = GetDC(nullptr), memory = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, kW, kH);
    SelectObject(memory, bitmap);
    POINT at = {0, 0};
    ClientToScreen(g_window, &at);
    BitBlt(memory, 0, 0, kW, kH, screen, at.x, at.y, SRCCOPY | CAPTUREBLT); // only what lies over this window
    BITMAPINFO info = {};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), kW, -kH, 1, 32, BI_RGB, kW * kH * 4, 0, 0, 0, 0};
    std::vector<char> bits(kW * kH * 4);
    GetDIBits(memory, bitmap, 0, kH, bits.data(), &info, DIB_RGB_COLORS);
    BITMAPFILEHEADER head = {0x4d42, static_cast<DWORD>(54 + bits.size()), 0, 0, 54};
    std::ofstream f(std::string("ime_") + name + ".bmp", std::ios::binary);
    f.write(reinterpret_cast<char*>(&head), sizeof head);
    f.write(reinterpret_cast<char*>(&info.bmiHeader), sizeof info.bmiHeader);
    f.write(bits.data(), static_cast<std::streamsize>(bits.size()));
    DeleteObject(bitmap);
    DeleteDC(memory);
    ReleaseDC(nullptr, screen);
    std::set<HWND> now;
    EnumWindows(listWindow, reinterpret_cast<LPARAM>(&now));
    std::printf("    the line of text on the screen: x %ld, y %ld to %ld\n", at.x + kX, at.y + kY, at.y + kY + kLine);
    for (HWND w : now)
        if (!g_known.count(w) && w != g_window)
        {
            char cls[80] = {};
            GetClassNameA(w, cls, 80);
            RECT r;
            GetWindowRect(w, &r);
            std::printf("    new window %s: x %ld, y %ld, %ld x %ld\n", cls, r.left, r.top, r.right - r.left, r.bottom - r.top);
        }
}

static ITfInputProcessorProfileMgr* g_profiles;
static ITfThreadMgr* g_thread;
static TfClientId g_client;
// What the method's own button in the taskbar does. Japanese starts with plain letters
static void open(DWORD mode)
{
    ITfCompartmentMgr* all = nullptr;
    if (!g_thread || FAILED(g_thread->QueryInterface(IID_PPV_ARGS(&all))))
        return;
    const struct
    {
        const GUID& id;
        LONG value;
    } list[] = {{GUID_COMPARTMENT_KEYBOARD_OPENCLOSE, 1}, {GUID_COMPARTMENT_KEYBOARD_INPUTMODE_CONVERSION, static_cast<LONG>(mode)}};
    for (const auto& i : list)
    {
        ITfCompartment* one = nullptr;
        if (FAILED(all->GetCompartment(i.id, &one)))
            continue;
        VARIANT was = {}, v = {};
        one->GetValue(&was);
        v.vt = VT_I4;
        v.lVal = i.value;
        const HRESULT r = one->SetValue(g_client, &v);
        std::printf("    switch: was %ld (type %d), set to %ld: 0x%08lx\n", was.lVal, was.vt, i.value, static_cast<unsigned long>(r));
        one->Release();
    }
    all->Release();
}
static bool use(const char* name, LANGID language, const wchar_t* service, const wchar_t* profile, DWORD mode)
{
    CLSID c;
    GUID p;
    CLSIDFromString(service, &c);
    CLSIDFromString(profile, &p);
    const HRESULT r = g_profiles->ActivateProfile(TF_PROFILETYPE_INPUTPROCESSOR, language, c, p, nullptr, TF_IPPMF_FORPROCESS | TF_IPPMF_DONTCARECURRENTINPUTLANGUAGE);
    wait(1.5);
    HIMC context = ImmGetContext(g_window);
    ImmSetOpenStatus(context, TRUE);
    DWORD conversion = 0, sentence = 0;
    ImmGetConversionStatus(context, &conversion, &sentence);
    ImmSetConversionStatus(context, mode, sentence);
    ImmReleaseContext(g_window, context);
    wait(0.5);
    if (language == 0x0411)
        open(mode);
    wait(0.5);
    platform::Info info;
    platform::info(info);
    std::printf("\n== %s (0x%08lx; layout %p; the extension says '%s')\n", name, static_cast<unsigned long>(r), static_cast<void*>(GetKeyboardLayout(0)), info.method.c_str());
    setText(g_field, Str(), false);
    focusField(g_field);
    wait(0.3);
    return SUCCEEDED(r);
}

static void clear()
{
    finishComposition(g_field, false);
    setText(g_field, Str(), false);
    focusField(g_field); // Escape takes the focus away
    wait(0.3);
}
static void expect(const char* text, const char* what)
{
    const bool ok = toUtf8(getText(g_field)) == text && query(g_field, QComposing) == 0;
    g_failed += !ok;
    std::printf("  %s %s: %s\n", ok ? "ok  " : "FAIL", what, state().c_str());
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    SetConsoleOutputCP(CP_UTF8);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (SUCCEEDED(CoCreateInstance(CLSID_TF_ThreadMgr, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&g_thread))))
        g_thread->Activate(&g_client);
    EnumWindows(listWindow, reinterpret_cast<LPARAM>(&g_known));
    WNDCLASSW cls = {};
    cls.lpfnWndProc = procedure;
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpszClassName = L"GMTextInputTest";
    cls.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    RegisterClassW(&cls);
    RECT r = {0, 0, kW, kH};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_window = CreateWindowExW(WS_EX_TOPMOST, L"GMTextInputTest", L"GMTextInput input methods", WS_OVERLAPPEDWINDOW, 200, 120, r.right - r.left, r.bottom - r.top, nullptr, nullptr, cls.hInstance, nullptr);
    g_font = CreateFontW(-22, 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Yu Gothic UI");
    ShowWindow(g_window, SW_SHOW);
    SetForegroundWindow(g_window);

    g_field = createField([](Event, double) {});
    const int font = createFont(kLine, false);
    if (font != 1)
        return 4;
    setFieldFont(g_field, font);
    setSize(g_field, 700, kLine);
    setOption(g_field, NoLearning, 1);
    wait(1);
    focusField(g_field);
    wait(1);
    if (GetForegroundWindow() != g_window)
    {
        // Windows doesn't let a program come to the front by itself while another one has the keyboard
        HWND front = GetForegroundWindow();
        char cls[80] = "nothing: is the screen locked?";
        DWORD process = 0;
        if (front)
        {
            GetClassNameA(front, cls, 80);
            GetWindowThreadProcessId(front, &process);
        }
        LASTINPUTINFO last = {sizeof(LASTINPUTINFO), 0};
        GetLastInputInfo(&last);
        std::printf("in front is %s (process %lu), last input %lu s ago\n", cls, process, (GetTickCount() - last.dwTime) / 1000);
        if (front && front == GetConsoleWindow()) // the task's own
            ShowWindow(front, SW_HIDE);
        wait(0.5);
        ShowWindow(g_window, SW_MINIMIZE);
        ShowWindow(g_window, SW_RESTORE);
        SetForegroundWindow(g_window);
        wait(1);
    }
    std::printf("in front: %d\n", GetForegroundWindow() == g_window);

    ITfInputProcessorProfiles* profiles = nullptr;
    CoCreateInstance(CLSID_TF_InputProcessorProfiles, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&profiles));
    if (!profiles || FAILED(profiles->QueryInterface(IID_PPV_ARGS(&g_profiles))))
        return 5;

    std::printf("\n== the layout of this user\n");
    type("abc");
    expect("abc", "plain letters");

    if (use("Korean", 0x0412, L"{A028AE76-01B1-46C2-99C4-ACD9858AE02F}", L"{B5FE1F02-D5F2-4445-9C03-C568F23C99A1}", IME_CMODE_NATIVE))
    {
        type("gks");
        std::printf("  typed gks: %s\n", state().c_str());
        type("rmf");
        std::printf("  typed rmf: %s\n", state().c_str());
        picture("korean");
        press(VK_SPACE);
        wait(0.4);
        expect("한글 ", "space ends it");
        type("rk");
        press(VK_LEFT);
        wait(0.4);
        std::printf("  a syllable, then Left: %s\n", state().c_str());
    }
    // The program is on every PC, its dictionary comes with Windows' Japanese language feature. Without it there are only plain letters
    WIN32_FIND_DATAW found;
    const HANDLE dictionary = FindFirstFileW(L"C:\\Windows\\IME\\IMEJP\\DICTS\\*.dic", &found);
    if (dictionary == INVALID_HANDLE_VALUE)
        std::printf("\n== Japanese: not tried, its dictionary is not on this PC\n");
    else if (use("Japanese", 0x0411, L"{03B5835F-F03C-411B-9CE2-AA23E1171E36}", L"{A76C93D9-5523-4E90-AAFA-4DB112F9AC76}", IME_CMODE_NATIVE | IME_CMODE_FULLSHAPE | IME_CMODE_ROMAN))
    {
        type("nihongo");
        std::printf("  typed nihongo: %s\n", state().c_str());
        press(VK_SPACE);
        wait(0.8);
        std::printf("  space: %s\n", state().c_str());
        press(VK_SPACE);
        wait(1);
        std::printf("  space again, the list: %s\n", state().c_str());
        picture("japanese");
        for (int i = 0; i < 4; i++)
            press(VK_ESCAPE);
        wait(0.4);
        expect("", "Escape throws it away");
        clear();
        type("nihongo");
        press(VK_SPACE);
        wait(0.6);
        press(VK_RETURN);
        wait(0.5);
        expect("日本語", "space and Enter");
        type("wo");
        press(VK_RETURN);
        wait(0.4);
        expect("日本語を", "more behind it");
        type("kyouhaiitenkidesu");
        press(VK_SPACE);
        wait(0.8);
        std::printf("  a sentence: %s\n", state().c_str());
        picture("sentence");
        finishComposition(g_field, true);
        wait(0.5);
        std::printf("  kept by the game: %s\n", state().c_str());
    }
    if (use("Chinese, Pinyin", 0x0804, L"{81D4E9C9-1D3B-41BC-9E6C-4B40BF79E35E}", L"{FA550B04-5AD7-411F-A5AC-CA038EC515D7}", IME_CMODE_NATIVE))
    {
        type("nihao");
        wait(0.8);
        std::printf("  typed nihao: %s\n", state().c_str());
        picture("chinese");
        press(VK_SPACE);
        wait(0.6);
        expect("你好", "space takes the first");
    }
    if (use("Korean, a password", 0x0412, L"{A028AE76-01B1-46C2-99C4-ACD9858AE02F}", L"{B5FE1F02-D5F2-4445-9C03-C568F23C99A1}", IME_CMODE_NATIVE))
    {
        setOption(g_field, Password, 1);
        wait(0.5);
        type("gks");
        expect("gks", "a password gets the plain letters");
    }
    blurField();
    platform::shutdown();
    destroyAll();
    DestroyWindow(g_window);
    std::printf("\n%d failed\n", g_failed);
    return g_failed != 0;
}
