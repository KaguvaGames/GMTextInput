// The Mac's real input methods against the extension's own code, without GameMaker: a window with one field, key events, and what came out.
// It switches on the input sources that it needs, and afterwards off again, and selects the one that was selected.
//     bash tests/ime_mac.sh        (somebody must be logged in at the Mac)
#include "ti_core.h"

#import <Carbon/Carbon.h>
#import <Cocoa/Cocoa.h>

#include <cstdio>
#include <string>
#include <vector>

using namespace gmtextinput;

static NSWindow* g_window;
static int g_field;
static int g_failed = 0;

static void wait(double seconds) { [NSRunLoop.mainRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.01]];
    const double end = now() + seconds;
    while (now() < end)
        @autoreleasepool
        {
            NSEvent* e = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:0.02] inMode:NSDefaultRunLoopMode dequeue:YES];
            if (e)
                [NSApp sendEvent:e];
        }
}

static std::string state()
{
    const std::string text = toUtf8(getText(g_field));
    std::string s = "'" + text + "' caret " + std::to_string(static_cast<int>(query(g_field, QCaret)));
    if (query(g_field, QComposing) != 0)
    {
        s += ", composing " + std::to_string(static_cast<int>(query(g_field, QCompLength))) + " letters, clauses";
        for (const Clause& c : getClauses(g_field))
            s += " " + std::to_string(c.start) + "+" + std::to_string(c.length) + (c.style == ClauseStyle::Target ? "!" : "");
    }
    return s;
}

static void press(unsigned short code, NSEventModifierFlags flags = 0)
{
    // the letters come from the layout, as with a real keyboard
    for (const bool down : {true, false})
    {
        CGEventRef c = CGEventCreateKeyboardEvent(nullptr, code, down);
        CGEventSetFlags(c, static_cast<CGEventFlags>(flags));
        NSEvent* raw = [NSEvent eventWithCGEvent:c];
        NSEvent* e = [NSEvent keyEventWithType:down ? NSEventTypeKeyDown : NSEventTypeKeyUp location:NSZeroPoint modifierFlags:flags timestamp:NSProcessInfo.processInfo.systemUptime
                                  windowNumber:g_window.windowNumber context:nil characters:raw.characters charactersIgnoringModifiers:raw.charactersIgnoringModifiers isARepeat:NO keyCode:code];
        CFRelease(c);
        [NSApp postEvent:e atStart:NO];
        wait(0.06);
    }
}

static unsigned short codeOf(char c)
{
    static const char* keys = "asdfhgzxcv\0bqweryt123465=97-80]ou[ip\rlj'k;\\,/nm.\t `";
    for (unsigned short i = 0; i < 51; i++)
        if (keys[i] == c && c)
            return i;
    return 49;
}
static void type(const char* s)
{
    for (; *s; s++)
        press(codeOf(*s));
    wait(0.5);
}

// Windows of the input methods: where is the list of candidates?
static void candidates()
{
    const gmtextinput::Rect caret = windowRect(static_cast<int>(query(g_field, QCompStart)), static_cast<int>(query(g_field, QCaret)));
    NSRect client = [g_window convertRectToScreen:g_window.contentView.frame];
    const double scale = g_window.backingScaleFactor, screenH = NSScreen.screens.firstObject.frame.size.height;
    std::printf("    the composition on the screen: x %.0f, y %.0f to %.0f\n", client.origin.x + caret.x / scale, screenH - NSMaxY(client) + caret.y / scale, screenH - NSMaxY(client) + (caret.y + caret.h) / scale);
    CFArrayRef all = CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly, kCGNullWindowID);
    for (NSDictionary* w in (__bridge NSArray*)all)
    {
        NSString* owner = w[(__bridge NSString*)kCGWindowOwnerName];
        const int layer = [w[(__bridge NSString*)kCGWindowLayer] intValue];
        CGRect r;
        CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)w[(__bridge NSString*)kCGWindowBounds], &r);
        if (layer > 25 && layer < 2000 && r.size.width < 900 && ([owner containsString:@"IM"] || [owner containsString:@"Input"] || [owner containsString:@"ime"] || [owner containsString:@"UIAgent"]))
            std::printf("    window of %s: x %.0f, y %.0f, %.0f x %.0f, layer %d\n", owner.UTF8String, r.origin.x, r.origin.y, r.size.width, r.size.height, layer);
    }
    CFRelease(all);
}

static TISInputSourceRef source(NSString* name)
{
    NSDictionary* want = @{(__bridge NSString*)kTISPropertyInputSourceID : name};
    CFArrayRef list = TISCreateInputSourceList((__bridge CFDictionaryRef)want, true);
    if (!list || CFArrayGetCount(list) == 0)
        return nullptr;
    auto s = static_cast<TISInputSourceRef>(const_cast<void*>(CFArrayGetValueAtIndex(list, 0)));
    CFRetain(s);
    CFRelease(list);
    return s;
}
static bool enabled(TISInputSourceRef s) { return CFBooleanGetValue(static_cast<CFBooleanRef>(TISGetInputSourceProperty(s, kTISPropertyInputSourceIsEnabled))); }

static std::vector<TISInputSourceRef> g_mine; // switched on here
static bool use(NSString* parent, NSString* name)
{
    for (NSString* n in @[ parent, name ])
    {
        if (n.length == 0)
            continue;
        TISInputSourceRef s = source(n);
        if (!s)
        {
            std::printf("  no %s\n", n.UTF8String);
            return false;
        }
        if (!enabled(s))
        {
            TISEnableInputSource(s);
            g_mine.push_back(s);
        }
    }
    wait(1);
    const OSStatus r = TISSelectInputSource(source(name));
    wait(1.5);
    TISInputSourceRef is = TISCopyCurrentKeyboardInputSource();
    NSString* now = (__bridge NSString*)TISGetInputSourceProperty(is, kTISPropertyInputSourceID);
    platform::Info info;
    platform::info(info);
    std::printf("\n== %s (select %d; now %s; the extension says '%s')\n", name.UTF8String, static_cast<int>(r), now.UTF8String, info.method.c_str());
    return [now isEqualToString:name];
}

static void clear()
{
    finishComposition(g_field, false);
    setText(g_field, Str(), false);
    wait(0.3);
}
static void expect(const char* text, const char* what)
{
    const std::string is = toUtf8(getText(g_field));
    const bool ok = is == text && query(g_field, QComposing) == 0;
    g_failed += !ok;
    std::printf("  %s %s: %s\n", ok ? "ok  " : "FAIL", what, state().c_str());
}

int main()
{
    @autoreleasepool
    {
        setvbuf(stdout, nullptr, _IOLBF, 0);
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        g_window = [[NSWindow alloc] initWithContentRect:NSMakeRect(300, 300, 640, 360) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
        g_window.title = @"GMTextInput input methods";
        [g_window makeKeyAndOrderFront:nil];
        [NSApp finishLaunching];
        [NSApp activateIgnoringOtherApps:YES];
        wait(1.5);
        std::printf("active %d, key window %d\n", NSApp.active, g_window.isKeyWindow);

        TISInputSourceRef before = TISCopyCurrentKeyboardInputSource();
        const double scale = g_window.backingScaleFactor;
        g_field = createField([](Event, double) {});
        const int font = createFont(24, false);
        std::vector<float> widths;
        const auto wide = [&](int from, int to, float w) {
            for (int c = from; c < to; c++)
                widths.insert(widths.end(), {static_cast<float>(c), 0.0f, w});
        };
        wide(0x20, 0x250, 10);
        wide(0x3000, 0x3200, 18);
        wide(0x4e00, 0xa000, 18);
        wide(0xac00, 0xd7a4, 18);
        setGlyphs(font, widths.data(), static_cast<int>(widths.size() / 3));
        setFieldFont(g_field, font);
        setSize(g_field, 500, 24);
        place(g_field, 60 * scale, 100 * scale, scale, scale, 640 * scale, 360 * scale);
        focusField(g_field);
        wait(1);

        if (use(@"", @"com.apple.keylayout.Spanish-ISO"))
        {
            clear();
            press(39); // the dead acute
            wait(0.3);
            std::printf("  after the dead key: %s\n", state().c_str());
            type("a");
            expect("á", "dead key and a");
        }
        if (use(@"com.apple.inputmethod.Korean", @"com.apple.inputmethod.Korean.2SetKorean"))
        {
            clear();
            type("gks");
            std::printf("  typed gks: %s\n", state().c_str());
            type("rmf");
            std::printf("  typed rmf: %s\n", state().c_str());
            press(49);
            wait(0.4);
            expect("한글 ", "space ends it");
        }
        if (use(@"com.apple.inputmethod.Kotoeri.RomajiTyping", @"com.apple.inputmethod.Kotoeri.RomajiTyping.Japanese"))
        {
            clear();
            type("nihongo");
            std::printf("  typed nihongo: %s\n", state().c_str());
            press(49);
            wait(0.8);
            std::printf("  space: %s\n", state().c_str());
            press(49);
            wait(1);
            std::printf("  space again, the list: %s\n", state().c_str());
            candidates();
            press(53);
            press(53);
            wait(0.5);
            std::printf("  Escape twice: %s\n", state().c_str());
            clear();
            type("nihongo");
            press(49);
            wait(0.6);
            press(36);
            wait(0.5);
            expect("日本語", "space and Enter");
        }
        if (use(@"com.apple.inputmethod.SCIM", @"com.apple.inputmethod.SCIM.ITABC"))
        {
            clear();
            type("nihao");
            wait(0.8);
            std::printf("  typed nihao: %s\n", state().c_str());
            candidates();
            press(49);
            wait(0.5);
            expect("你好", "space takes the first");
        }
        if (use(@"", @"com.apple.inputmethod.Korean.2SetKorean"))
        {
            // a password must never reach an input method
            clear();
            setOption(g_field, Password, 1);
            wait(1);
            type("gks");
            TISInputSourceRef is = TISCopyCurrentKeyboardInputSource();
            std::printf("  in a password: %s, %d letters, composing %d\n", ((__bridge NSString*)TISGetInputSourceProperty(is, kTISPropertyInputSourceID)).UTF8String, static_cast<int>(query(g_field, QLength)),
                        static_cast<int>(query(g_field, QComposing)));
            expect("gks", "a password gets the plain letters");
        }
        blurField();
        TISSelectInputSource(before);
        wait(1);
        for (auto i = g_mine.rbegin(); i != g_mine.rend(); ++i)
            TISDisableInputSource(*i);
        wait(1);
        destroyAll();
        platform::shutdown();
        std::printf("\n%d failed\n", g_failed);
    }
    return g_failed != 0;
}
