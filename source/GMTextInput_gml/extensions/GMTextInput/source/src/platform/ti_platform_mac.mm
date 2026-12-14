// macOS: a small view of our own in the game's window is the first responder while a field has the focus. It speaks
// NSTextInputClient, so every input method, dead keys, the list of accents on a held key and the emoji palette work, and the Mac's
// own key bindings decide what a key does (also the player's own ones).
#include "ti_keys.h"

#import <Carbon/Carbon.h>
#import <Cocoa/Cocoa.h>

#include <algorithm>

using namespace gmtextinput;

namespace
{

bool g_active = false, g_secret = false, g_secure = false, g_retaking = false;

void onMain(const std::function<void()>& f)
{
    const auto guarded = [&] {
        @try
        {
            f();
        }
        @catch (NSException* e) // it must not unwind through GameMaker
        {
            NSLog(@"GMTextInput: %@", e.name);
        }
    };
    if (NSThread.isMainThread)
        guarded();
    else
        dispatch_sync(dispatch_get_main_queue(), ^{ guarded(); });
}

Str fromNS(NSString* s)
{
    std::u16string w(s.length, u'\0');
    [s getCharacters:reinterpret_cast<unichar*>(w.data()) range:NSMakeRange(0, s.length)];
    return fromUtf16(w.data(), w.size());
}
NSString* toNS(const Str& s)
{
    const std::u16string w = toUtf16(s);
    return [NSString stringWithCharacters:reinterpret_cast<const unichar*>(w.data()) length:w.size()];
}
NSString* plain(id string) { return [string isKindOfClass:NSAttributedString.class] ? ((NSAttributedString*)string).string : (NSString*)string; }

// A password's letters stay hidden from programs that listen to the keyboard
void secure(bool on)
{
    if (on == g_secure)
        return;
    g_secure = on;
    if (on)
        EnableSecureEventInput();
    else
        DisableSecureEventInput();
}

} // namespace

@interface GMTextInputView : NSView <NSTextInputClient>
@property(nonatomic, strong) NSEvent* event;
@end

static GMTextInputView* g_view = nil;
static __weak NSResponder* g_before = nil;

@implementation GMTextInputView

- (BOOL)acceptsFirstResponder { return g_active; }
- (NSView*)hitTest:(NSPoint)point { return nil; } // the mouse is the game's
- (BOOL)isAccessibilityElement { return NO; }

- (BOOL)resignFirstResponder
{
    // a click on GameMaker's view makes that the first responder: the field keeps the keyboard until it is blurred
    if (g_active && !g_retaking)
    {
        g_retaking = true;
        dispatch_async(dispatch_get_main_queue(), ^{
            g_retaking = false;
            if (g_active && g_view.window && g_view.window.firstResponder != g_view)
                [g_view.window makeFirstResponder:g_view];
        });
    }
    return [super resignFirstResponder];
}

static int modifiersOf(NSEvent* e)
{
    const NSEventModifierFlags f = e.modifierFlags;
    return (f & NSEventModifierFlagShift ? kShift : 0) | (f & NSEventModifierFlagControl ? kCtrl : 0) | (f & NSEventModifierFlagOption ? kAlt : 0) | (f & NSEventModifierFlagCommand ? kCmd : 0);
}

- (void)keyDown:(NSEvent*)e
{
    self.event = e;
    [self interpretKeyEvents:@[e]];
    self.event = nil;
}

- (void)flagsChanged:(NSEvent*)e { [self.nextResponder flagsChanged:e]; }

- (BOOL)performKeyEquivalent:(NSEvent*)e
{
    if (!g_active || self.window.firstResponder != self || e.type != NSEventTypeKeyDown)
        return NO;
    NSString* s = e.charactersIgnoringModifiers.uppercaseString;
    if (s.length != 1)
        return NO;
    const unichar c = [s characterAtIndex:0];
    Cmd cmd = Cmd::Left;
    bool extend = false;
    if (c < 'A' || c > 'Z' || !commandFor(c, modifiersOf(e), true, cmd, extend))
        return NO;
    hardCommand(cmd, extend);
    return YES;
}

- (void)doCommandBySelector:(SEL)selector
{
    struct Entry
    {
        const char* name;
        Cmd cmd;
        bool extend;
    };
    static const Entry entries[] = {
        {"moveLeft:", Cmd::Left, false}, {"moveRight:", Cmd::Right, false}, {"moveBackward:", Cmd::Left, false}, {"moveForward:", Cmd::Right, false},
        {"moveUp:", Cmd::Up, false}, {"moveDown:", Cmd::Down, false}, {"moveWordLeft:", Cmd::WordLeft, false}, {"moveWordRight:", Cmd::WordRight, false},
        {"moveWordBackward:", Cmd::WordLeft, false}, {"moveWordForward:", Cmd::WordRight, false},
        {"moveToLeftEndOfLine:", Cmd::LineStart, false}, {"moveToRightEndOfLine:", Cmd::LineEnd, false}, {"moveToBeginningOfLine:", Cmd::LineStart, false}, {"moveToEndOfLine:", Cmd::LineEnd, false},
        {"moveToBeginningOfParagraph:", Cmd::LineStart, false}, {"moveToEndOfParagraph:", Cmd::LineEnd, false},
        {"moveToBeginningOfDocument:", Cmd::Start, false}, {"moveToEndOfDocument:", Cmd::End, false}, {"scrollToBeginningOfDocument:", Cmd::Start, false}, {"scrollToEndOfDocument:", Cmd::End, false},
        {"pageUp:", Cmd::PageUp, false}, {"pageDown:", Cmd::PageDown, false}, {"scrollPageUp:", Cmd::PageUp, false}, {"scrollPageDown:", Cmd::PageDown, false},
        {"moveLeftAndModifySelection:", Cmd::Left, true}, {"moveRightAndModifySelection:", Cmd::Right, true}, {"moveBackwardAndModifySelection:", Cmd::Left, true}, {"moveForwardAndModifySelection:", Cmd::Right, true},
        {"moveUpAndModifySelection:", Cmd::Up, true}, {"moveDownAndModifySelection:", Cmd::Down, true}, {"moveWordLeftAndModifySelection:", Cmd::WordLeft, true}, {"moveWordRightAndModifySelection:", Cmd::WordRight, true},
        {"moveToLeftEndOfLineAndModifySelection:", Cmd::LineStart, true}, {"moveToRightEndOfLineAndModifySelection:", Cmd::LineEnd, true},
        {"moveToBeginningOfLineAndModifySelection:", Cmd::LineStart, true}, {"moveToEndOfLineAndModifySelection:", Cmd::LineEnd, true},
        {"moveParagraphBackwardAndModifySelection:", Cmd::Up, true}, {"moveParagraphForwardAndModifySelection:", Cmd::Down, true},
        {"moveToBeginningOfDocumentAndModifySelection:", Cmd::Start, true}, {"moveToEndOfDocumentAndModifySelection:", Cmd::End, true},
        {"pageUpAndModifySelection:", Cmd::PageUp, true}, {"pageDownAndModifySelection:", Cmd::PageDown, true},
        {"deleteBackward:", Cmd::DeleteBack, false}, {"deleteForward:", Cmd::DeleteForward, false}, {"deleteBackwardByDecomposingPreviousCharacter:", Cmd::DeleteBack, false},
        {"deleteWordBackward:", Cmd::DeleteWordBack, false}, {"deleteWordForward:", Cmd::DeleteWordForward, false},
        {"deleteToBeginningOfLine:", Cmd::DeleteToLineStart, false}, {"deleteToEndOfLine:", Cmd::DeleteToLineEnd, false}, {"deleteToBeginningOfParagraph:", Cmd::DeleteToLineStart, false}, {"deleteToEndOfParagraph:", Cmd::DeleteToLineEnd, false},
        {"insertTab:", Cmd::Tab, false}, {"insertBacktab:", Cmd::Tab, true}, {"cancelOperation:", Cmd::Cancel, false}, {"selectAll:", Cmd::SelectAll, false},
        {"copy:", Cmd::Copy, false}, {"cut:", Cmd::Cut, false}, {"paste:", Cmd::Paste, false}};
    const char* name = sel_getName(selector);
    if (!strcmp(name, "insertNewline:") || !strcmp(name, "insertLineBreak:") || !strcmp(name, "insertNewlineIgnoringFieldEditor:"))
    {
        hardCommand(Cmd::NewLine, (self.event.modifierFlags & NSEventModifierFlagShift) != 0);
        return;
    }
    for (const Entry& e : entries)
        if (!strcmp(name, e.name))
        {
            hardCommand(e.cmd, e.extend);
            return;
        }
}

// Places in the text, in UTF-16 units for the Mac
- (NSRange)rangeOf:(int)from to:(int)to in:(const Str&)text
{
    const int a = toUtf16Index(text, from);
    return NSMakeRange(static_cast<NSUInteger>(a), static_cast<NSUInteger>(toUtf16Index(text, to) - a));
}

- (void)insertText:(id)string replacementRange:(NSRange)range
{
    Str s = fromNS(plain(string));
    if (range.location == NSNotFound)
        typed(s);
    else
    {
        Snapshot now;
        if (snapshot(now))
            typedOver(s, fromUtf16Index(now.text, static_cast<int>(range.location)), fromUtf16Index(now.text, static_cast<int>(NSMaxRange(range))));
        wipe(now.text);
    }
    wipe(s);
}

- (void)setMarkedText:(id)string selectedRange:(NSRange)selected replacementRange:(NSRange)range
{
    const Str s = fromNS(plain(string));
    __block std::vector<Clause> clauses;
    if ([string isKindOfClass:NSAttributedString.class])
    {
        NSAttributedString* a = string;
        const Str* text = &s;
        [a enumerateAttribute:NSMarkedClauseSegmentAttributeName inRange:NSMakeRange(0, a.length) options:0 usingBlock:^(id value, NSRange r, BOOL*) {
            NSNumber* line = [a attribute:NSUnderlineStyleAttributeName atIndex:r.location effectiveRange:nil];
            const int from = fromUtf16Index(*text, static_cast<int>(r.location)), to = fromUtf16Index(*text, static_cast<int>(NSMaxRange(r)));
            clauses.push_back({from, to - from, (line.integerValue & 0xf) == NSUnderlineStyleThick ? ClauseStyle::Target : value ? ClauseStyle::Converted : ClauseStyle::Typed});
        }];
        if (clauses.size() == 1 && clauses[0].style == ClauseStyle::Converted)
            clauses[0].style = ClauseStyle::Typed; // nothing is chosen yet
    }
    const int caret = selected.location == NSNotFound ? static_cast<int>(s.size()) : fromUtf16Index(s, static_cast<int>(NSMaxRange(selected)));
    if (range.location != NSNotFound)
    {
        Snapshot now;
        if (snapshot(now) && !now.composing)
            composeOver(s, caret, fromUtf16Index(now.text, static_cast<int>(range.location)), fromUtf16Index(now.text, static_cast<int>(NSMaxRange(range))));
        wipe(now.text);
    }
    compose(s, caret, clauses);
}

- (void)unmarkText { composeEnd(true); }

- (BOOL)hasMarkedText
{
    Snapshot s;
    const bool yes = snapshot(s) && s.composing;
    wipe(s.text);
    return yes;
}

- (NSRange)markedRange
{
    Snapshot s;
    const NSRange r = snapshot(s) && s.composing ? [self rangeOf:s.compStart to:s.compStart + s.compLength in:s.text] : NSMakeRange(NSNotFound, 0);
    wipe(s.text);
    return r;
}

- (NSRange)selectedRange
{
    Snapshot s;
    const NSRange r = snapshot(s) ? [self rangeOf:std::min(s.anchor, s.caret) to:std::max(s.anchor, s.caret) in:s.text] : NSMakeRange(NSNotFound, 0);
    wipe(s.text);
    return r;
}

- (NSAttributedString*)attributedSubstringForProposedRange:(NSRange)range actualRange:(NSRangePointer)actual
{
    Snapshot s;
    if (!snapshot(s) || s.option[Password])
    {
        wipe(s.text);
        return nil;
    }
    const int from = fromUtf16Index(s.text, static_cast<int>(std::min<NSUInteger>(range.location, INT_MAX / 2)));
    const int to = fromUtf16Index(s.text, static_cast<int>(std::min<NSUInteger>(NSMaxRange(range), INT_MAX / 2)));
    if (to <= from)
        return nil;
    if (actual)
        *actual = [self rangeOf:from to:to in:s.text];
    return [[NSAttributedString alloc] initWithString:toNS(s.text.substr(static_cast<std::size_t>(from), static_cast<std::size_t>(to - from)))];
}

- (NSArray<NSAttributedStringKey>*)validAttributesForMarkedText { return @[NSUnderlineStyleAttributeName, NSMarkedClauseSegmentAttributeName]; }

// GameMaker's window pixels -> the content view's points, y from below
- (NSRect)rectFrom:(int)from to:(int)to windowWidth:(double)w windowHeight:(double)h
{
    const NSRect all = self.window.contentView.bounds;
    const double sx = w > 0 ? all.size.width / w : 1, sy = h > 0 ? all.size.height / h : 1;
    const gmtextinput::Rect r = windowRect(from, to);
    return NSMakeRect(r.x * sx, all.size.height - (r.y + r.h) * sy, r.w * sx, r.h * sy);
}

- (NSRect)firstRectForCharacterRange:(NSRange)range actualRange:(NSRangePointer)actual
{
    Snapshot s;
    if (!snapshot(s) || !self.window)
        return NSZeroRect;
    int from = fromUtf16Index(s.text, static_cast<int>(std::min<NSUInteger>(range.location, INT_MAX / 2)));
    int to = fromUtf16Index(s.text, static_cast<int>(std::min<NSUInteger>(NSMaxRange(range), INT_MAX / 2)));
    if (range.location == NSNotFound)
        from = to = s.caret;
    wipe(s.text);
    if (actual)
        *actual = range;
    const NSRect inContent = [self rectFrom:from to:to windowWidth:s.windowW windowHeight:s.windowH];
    return [self.window convertRectToScreen:[self.window.contentView convertRect:inContent toView:nil]];
}

- (NSUInteger)characterIndexForPoint:(NSPoint)point
{
    Snapshot s;
    if (!snapshot(s) || !self.window)
        return NSNotFound;
    const NSPoint p = [self.window.contentView convertPoint:[self.window convertPointFromScreen:point] fromView:nil];
    const NSRect all = self.window.contentView.bounds;
    const double sx = s.windowW > 0 ? all.size.width / s.windowW : 1, sy = s.windowH > 0 ? all.size.height / s.windowH : 1;
    const int i = windowIndex(p.x / sx, (all.size.height - p.y) / sy);
    const NSUInteger r = static_cast<NSUInteger>(toUtf16Index(s.text, i));
    wipe(s.text);
    return r;
}

@end

namespace gmtextinput::platform
{

namespace
{

NSWindow* gameWindow()
{
    if (g_view.window)
        return g_view.window;
    NSWindow* best = nil;
    for (NSWindow* w in NSApp.windows)
        if (w.visible && w.contentView && ![w isKindOfClass:NSPanel.class] && (!best || w.frame.size.width * w.frame.size.height > best.frame.size.width * best.frame.size.height))
            best = w;
    return best;
}

void setUp(const Snapshot& s)
{
    g_secret = s.option[Password] != 0;
    // passwords are typed with a Latin keyboard, as in every Mac program; the player's own comes back by itself afterwards
    g_view.inputContext.allowedInputSourceLocales = g_secret ? @[NSAllRomanInputSourcesLocaleIdentifier] : nil;
    secure(g_secret && NSApp.active);
}

} // namespace

int focus(const Snapshot& s)
{
    int result = Failed;
    onMain([&] {
        NSWindow* w = gameWindow();
        if (!w)
            return;
        if (!g_view)
        {
            g_view = [[GMTextInputView alloc] initWithFrame:NSMakeRect(0, 0, 1, 1)];
            NSNotificationCenter* center = NSNotificationCenter.defaultCenter;
            [center addObserverForName:NSApplicationDidResignActiveNotification object:nil queue:nil usingBlock:^(NSNotification*) { secure(false); }];
            [center addObserverForName:NSApplicationDidBecomeActiveNotification object:nil queue:nil usingBlock:^(NSNotification*) { secure(g_active && g_secret); }];
        }
        if (g_view.window != w)
            [w.contentView addSubview:g_view];
        if (w.firstResponder != g_view)
            g_before = w.firstResponder;
        g_active = true;
        [w makeFirstResponder:g_view];
        setUp(s);
        result = Ok;
    });
    return result;
}

void blur()
{
    onMain([] {
        if (!g_active)
            return;
        g_active = false;
        secure(false);
        g_view.inputContext.allowedInputSourceLocales = nil;
        NSWindow* w = g_view.window;
        if (w.firstResponder == g_view)
            [w makeFirstResponder:g_before ? g_before : w.contentView];
    });
}

void changed(const Snapshot& s, unsigned dirty)
{
    if (dirty & kOptions)
        onMain([&] {
            if (g_active)
                setUp(s);
        });
}

void moved() { onMain([] { [g_view.inputContext invalidateCharacterCoordinates]; }); }
void cancelComposition(bool) { onMain([] { [g_view.inputContext discardMarkedText]; }); }

int copy(const Str& text)
{
    bool ok = false;
    onMain([&] {
        NSPasteboard* p = NSPasteboard.generalPasteboard;
        [p clearContents];
        ok = [p setString:toNS(text) forType:NSPasteboardTypeString];
    });
    return ok ? Ok : Failed;
}

int paste()
{
    Str s;
    Str* out = &s;
    onMain([=] {
        if (NSString* t = [NSPasteboard.generalPasteboard stringForType:NSPasteboardTypeString])
            *out = fromNS(t);
    });
    if (!s.empty())
        typed(s);
    return Ok;
}

int showKeyboard(bool) { return NotSupported; }

int emojiPicker()
{
    onMain([] { [NSApp orderFrontCharacterPalette:nil]; });
    return Ok;
}

void info(Info& out)
{
    out.backend = "NSTextInputClient";
    out.composes = out.emojiPicker = out.blocksKeys = true;
    Info* o = &out;
    onMain([=] {
        if (TISInputSourceRef source = TISCopyCurrentKeyboardInputSource())
        {
            if (auto* name = (__bridge NSString*)TISGetInputSourceProperty(source, kTISPropertyLocalizedName))
                o->method = name.UTF8String;
            CFRelease(source);
        }
    });
}

int simulateText(const Str& text)
{
    onMain([&] { [g_view insertText:toNS(text) replacementRange:NSMakeRange(NSNotFound, 0)]; });
    return Ok;
}

int simulateCompose(const Str& text, int caret, const std::vector<Clause>& clauses, bool commit)
{
    onMain([&] {
        if (commit)
        {
            [g_view insertText:toNS(text) replacementRange:NSMakeRange(NSNotFound, 0)];
            return;
        }
        NSMutableAttributedString* a = [[NSMutableAttributedString alloc] initWithString:toNS(text)];
        NSInteger n = 0;
        for (const Clause& c : clauses)
        {
            const int from = toUtf16Index(text, c.start), to = toUtf16Index(text, c.start + c.length);
            [a addAttributes:@{NSMarkedClauseSegmentAttributeName : @(n++), NSUnderlineStyleAttributeName : @(c.style == ClauseStyle::Target ? NSUnderlineStyleThick : NSUnderlineStyleSingle)}
                       range:NSMakeRange(static_cast<NSUInteger>(from), static_cast<NSUInteger>(to - from))];
        }
        [g_view setMarkedText:a selectedRange:NSMakeRange(static_cast<NSUInteger>(toUtf16Index(text, caret)), 0) replacementRange:NSMakeRange(NSNotFound, 0)];
    });
    return Ok;
}

// A key press for the window, so that it goes the whole way
int simulateKey(int key, int modifiers)
{
    struct Entry
    {
        int key;
        unsigned short code;
        unichar letter;
    };
    static const Entry entries[] = {
        {KeyLeft, 123, NSLeftArrowFunctionKey}, {KeyRight, 124, NSRightArrowFunctionKey}, {KeyDown, 125, NSDownArrowFunctionKey}, {KeyUp, 126, NSUpArrowFunctionKey},
        {KeyHome, 115, NSHomeFunctionKey}, {KeyEnd, 119, NSEndFunctionKey}, {KeyPageUp, 116, NSPageUpFunctionKey}, {KeyPageDown, 121, NSPageDownFunctionKey},
        {KeyBack, 51, 127}, {KeyDelete, 117, NSDeleteFunctionKey}, {KeyEnter, 36, '\r'}, {KeyTab, 48, '\t'}, {KeyEscape, 53, 27},
        {'A', 0, 'a'}, {'C', 8, 'c'}, {'V', 9, 'v'}, {'X', 7, 'x'}, {'Z', 6, 'z'}, {'Y', 16, 'y'}};
    for (const Entry& e : entries)
    {
        if (e.key != key)
            continue;
        int result = Failed;
        onMain([&] {
            NSEventModifierFlags flags = (modifiers & kShift ? NSEventModifierFlagShift : 0) | (modifiers & kCtrl ? NSEventModifierFlagControl : 0) | (modifiers & kAlt ? NSEventModifierFlagOption : 0)
                | (modifiers & kCmd ? NSEventModifierFlagCommand : 0);
            if (e.letter >= 0xf700)
                flags |= NSEventModifierFlagFunction | (e.letter <= NSRightArrowFunctionKey ? NSEventModifierFlagNumericPad : 0);
            const unichar c = key == KeyTab && (modifiers & kShift) ? 25 : e.letter; // back tab
            NSString* s = [NSString stringWithCharacters:&c length:1];
            NSWindow* w = g_view.window;
            NSEvent* event = [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags timestamp:NSProcessInfo.processInfo.systemUptime
                                          windowNumber:w.windowNumber context:nil characters:s charactersIgnoringModifiers:s isARepeat:NO keyCode:e.code];
            if (modifiers & kCmd && [g_view performKeyEquivalent:event])
                result = Ok;
            else if (event && w.firstResponder == g_view)
            {
                [g_view keyDown:event];
                result = Ok;
            }
        });
        return result;
    }
    return InvalidArgument;
}

void shutdown()
{
    blur();
    onMain([] { [g_view removeFromSuperview]; });
}

}
