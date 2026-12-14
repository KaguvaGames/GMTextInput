// iPhone and iPad: a view that draws nothing over the focused field, with the field behind it as its text (UITextInput). The system's
// keyboards, their input methods, dictation, autocorrect and autofill talk to that.
#include "ti_keys.h"

#import <UIKit/UIKit.h>

#include <algorithm>

using namespace gmtextinput;

namespace
{

bool g_active = false, g_leaving = false;
Snapshot g_options; // without the text
double g_windowW = 0, g_windowH = 0;
double g_selected = -1e9; // when the game or a key selected something

void onMain(const std::function<void()>& f)
{
    const auto guarded = [&] {
        @try
        {
            f();
        }
        @catch (NSException* e)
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

UIView* gameView()
{
    UIWindow* best = nil;
    for (UIScene* scene in UIApplication.sharedApplication.connectedScenes)
        if ([scene isKindOfClass:UIWindowScene.class])
            for (UIWindow* w in ((UIWindowScene*)scene).windows)
                if (w.rootViewController && (!best || w.isKeyWindow))
                    best = w;
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    if (!best) // GameMaker's app has no scenes
        for (UIWindow* w in UIApplication.sharedApplication.windows)
            if (w.rootViewController && (!best || w.isKeyWindow))
                best = w;
#pragma clang diagnostic pop
    return best.rootViewController.view;
}

} // namespace

// Places in the text, in code points
@interface GMTextInputPosition : UITextPosition
@property(nonatomic) int index;
@end
@implementation GMTextInputPosition
@end

@interface GMTextInputRange : UITextRange
@property(nonatomic) int from, to;
@end
@implementation GMTextInputRange
- (UITextPosition*)start { return [self at:self.from]; }
- (UITextPosition*)end { return [self at:self.to]; }
- (BOOL)isEmpty { return self.from == self.to; }
- (UITextPosition*)at:(int)i
{
    GMTextInputPosition* p = [GMTextInputPosition new];
    p.index = i;
    return p;
}
@end

static GMTextInputPosition* positionAt(int i)
{
    GMTextInputPosition* p = [GMTextInputPosition new];
    p.index = i;
    return p;
}
static GMTextInputRange* rangeOf(int a, int b)
{
    GMTextInputRange* r = [GMTextInputRange new];
    r.from = std::min(a, b);
    r.to = std::max(a, b);
    return r;
}
static int indexOf(UITextPosition* p) { return [p isKindOfClass:GMTextInputPosition.class] ? ((GMTextInputPosition*)p).index : 0; }

@interface GMTextInputField : UIView <UITextInput>
@end

static GMTextInputField* g_view = nil;

@implementation GMTextInputField

@synthesize inputDelegate, markedTextStyle, tokenizer = _tokenizer;

- (instancetype)initWithFrame:(CGRect)frame
{
    if ((self = [super initWithFrame:frame]))
    {
        self.userInteractionEnabled = NO; // the fingers are the game's
        self.opaque = NO;
        self.backgroundColor = UIColor.clearColor;
        self.isAccessibilityElement = NO;
        _tokenizer = [[UITextInputStringTokenizer alloc] initWithTextInput:self];
    }
    return self;
}

- (BOOL)canBecomeFirstResponder { return g_active; }
- (BOOL)resignFirstResponder
{
    if (g_active && !g_leaving) // the key that hides an iPad's keyboard
        dispatch_async(dispatch_get_main_queue(), ^{
            if (g_active && !g_view.isFirstResponder)
                focusLost();
        });
    return [super resignFirstResponder];
}

// ---------------------------------------------------------------------------------------------------------------------
// What is asked for
// ---------------------------------------------------------------------------------------------------------------------
- (BOOL)isSecureTextEntry { return g_options.option[Password] != 0; }
- (UIKeyboardType)keyboardType
{
    switch (static_cast<KeyboardKind>(g_options.option[Keyboard]))
    {
    case KeyboardKind::Email: return UIKeyboardTypeEmailAddress;
    case KeyboardKind::Url: return UIKeyboardTypeURL;
    case KeyboardKind::Number: return UIKeyboardTypeNumberPad;
    case KeyboardKind::Decimal: return UIKeyboardTypeDecimalPad;
    case KeyboardKind::Phone: return UIKeyboardTypePhonePad;
    case KeyboardKind::Search: return UIKeyboardTypeWebSearch;
    case KeyboardKind::Ascii: return UIKeyboardTypeASCIICapable;
    default: return UIKeyboardTypeDefault;
    }
}
- (UIReturnKeyType)returnKeyType
{
    switch (static_cast<ReturnKind>(g_options.option[ReturnKey]))
    {
    case ReturnKind::Done: return UIReturnKeyDone;
    case ReturnKind::Go: return UIReturnKeyGo;
    case ReturnKind::Next: return UIReturnKeyNext;
    case ReturnKind::Search: return UIReturnKeySearch;
    case ReturnKind::Send: return UIReturnKeySend;
    default: return g_options.option[Multiline] ? UIReturnKeyDefault : UIReturnKeyDone;
    }
}
- (UITextAutocapitalizationType)autocapitalizationType
{
    switch (static_cast<CapitalsKind>(g_options.option[Capitals]))
    {
    case CapitalsKind::Words: return UITextAutocapitalizationTypeWords;
    case CapitalsKind::Sentences: return UITextAutocapitalizationTypeSentences;
    case CapitalsKind::All: return UITextAutocapitalizationTypeAllCharacters;
    default: return UITextAutocapitalizationTypeNone;
    }
}
// 0 as the player has set it, 1 on, 2 off
- (int)corrects { return g_options.option[Password] ? 2 : g_options.option[Autocorrect]; }
- (UITextAutocorrectionType)autocorrectionType
{
    const int c = [self corrects];
    return c == 2 ? UITextAutocorrectionTypeNo : c == 1 ? UITextAutocorrectionTypeYes : UITextAutocorrectionTypeDefault;
}
- (UITextSpellCheckingType)spellCheckingType
{
    const int c = [self corrects];
    return c == 2 ? UITextSpellCheckingTypeNo : c == 1 ? UITextSpellCheckingTypeYes : UITextSpellCheckingTypeDefault;
}
// “ ” – … are in few games' fonts
- (UITextSmartQuotesType)smartQuotesType { return UITextSmartQuotesTypeNo; }
- (UITextSmartDashesType)smartDashesType { return UITextSmartDashesTypeNo; }
- (UITextContentType)textContentType
{
    switch (g_options.option[Autofill])
    {
    case 1: return UITextContentTypeUsername;
    case 2: return UITextContentTypePassword;
    case 3: return UITextContentTypeNewPassword;
    case 4: return UITextContentTypeEmailAddress;
    case 5: return UITextContentTypeOneTimeCode;
    case 6: return UITextContentTypeName;
    case 7: return UITextContentTypeGivenName;
    case 8: return UITextContentTypeFamilyName;
    case 9: return UITextContentTypeTelephoneNumber;
    case 10: return UITextContentTypeFullStreetAddress;
    case 11: return UITextContentTypeAddressCity;
    case 12: return UITextContentTypePostalCode;
    case 13: return UITextContentTypeCountryName;
    default: return nil;
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// Typing
// ---------------------------------------------------------------------------------------------------------------------
- (BOOL)hasText
{
    Snapshot s;
    const bool any = snapshot(s) && !s.text.empty();
    wipe(s.text);
    return any;
}
- (void)insertText:(NSString*)text
{
    if ([text isEqualToString:@"\n"])
    {
        hardCommand(Cmd::NewLine, false);
        return;
    }
    if ([text isEqualToString:@"\t"])
    {
        hardCommand(Cmd::Tab, false);
        return;
    }
    Str s = fromNS(text);
    typed(s);
    wipe(s);
}
- (void)deleteBackward { hardCommand(Cmd::DeleteBack, false); }

- (void)setMarkedText:(NSString*)text selectedRange:(NSRange)selected
{
    const Str s = text ? fromNS(text) : Str();
    const int caret = selected.location == NSNotFound ? static_cast<int>(s.size()) : fromUtf16Index(s, static_cast<int>(NSMaxRange(selected)));
    compose(s, caret, {{0, static_cast<int>(s.size()), ClauseStyle::Typed}});
}
- (void)unmarkText { composeEnd(true); }

- (UITextRange*)markedTextRange
{
    Snapshot s;
    UITextRange* r = snapshot(s) && s.composing ? rangeOf(s.compStart, s.compStart + s.compLength) : nil;
    wipe(s.text);
    return r;
}
- (UITextRange*)selectedTextRange
{
    Snapshot s;
    UITextRange* r = snapshot(s) ? rangeOf(s.anchor, s.caret) : nil;
    wipe(s.text);
    return r;
}
- (void)setSelectedTextRange:(UITextRange*)range
{
    GMTextInputRange* r = (GMTextInputRange*)range;
    if (!r)
        return;
    // A new selection makes the system take over its correction of the word before, and it ends that by collapsing the selection
    Snapshot s;
    const bool some = snapshot(s) && s.anchor != s.caret;
    const bool late = some && r.from == r.to && r.to == std::max(s.anchor, s.caret) && now() - g_selected < 0.6;
    wipe(s.text);
    if (!late)
        hardSelect(r.from, r.to);
}

- (NSString*)textInRange:(UITextRange*)range
{
    Snapshot s;
    if (!range || !snapshot(s))
        return @"";
    GMTextInputRange* r = (GMTextInputRange*)range;
    const int n = static_cast<int>(s.text.size()), a = std::clamp(r.from, 0, n), b = std::clamp(r.to, a, n);
    NSString* t = toNS(s.text.substr(static_cast<std::size_t>(a), static_cast<std::size_t>(b - a)));
    wipe(s.text);
    return t;
}
- (void)replaceRange:(UITextRange*)range withText:(NSString*)text
{
    GMTextInputRange* r = (GMTextInputRange*)range;
    Str s = fromNS(text);
    typedOver(s, r.from, r.to);
    wipe(s);
}

// ---------------------------------------------------------------------------------------------------------------------
// Places
// ---------------------------------------------------------------------------------------------------------------------
- (int)length
{
    Snapshot s;
    const int n = snapshot(s) ? static_cast<int>(s.text.size()) : 0;
    wipe(s.text);
    return n;
}
- (UITextPosition*)beginningOfDocument { return positionAt(0); }
- (UITextPosition*)endOfDocument { return positionAt([self length]); }
- (UITextRange*)textRangeFromPosition:(UITextPosition*)a toPosition:(UITextPosition*)b { return rangeOf(indexOf(a), indexOf(b)); }
// Offsets are UTF-16 units: the tokenizer counts in the NSStrings that it gets
- (UITextPosition*)positionFromPosition:(UITextPosition*)p offset:(NSInteger)offset
{
    Snapshot s;
    if (!snapshot(s))
        return nil;
    const NSInteger at = toUtf16Index(s.text, indexOf(p)) + offset, end = toUtf16Index(s.text, static_cast<int>(s.text.size()));
    UITextPosition* r = at < 0 || at > end ? nil : positionAt(fromUtf16Index(s.text, static_cast<int>(at)));
    wipe(s.text);
    return r;
}
- (UITextPosition*)positionFromPosition:(UITextPosition*)p inDirection:(UITextLayoutDirection)direction offset:(NSInteger)offset
{
    if (direction == UITextLayoutDirectionLeft || direction == UITextLayoutDirectionRight)
        return [self positionFromPosition:p offset:direction == UITextLayoutDirectionLeft ? -offset : offset];
    const gmtextinput::Rect r = windowRect(indexOf(p), indexOf(p));
    return positionAt(windowIndex(r.x, r.y + r.h * (direction == UITextLayoutDirectionUp ? 0.5 - static_cast<double>(offset) : 0.5 + static_cast<double>(offset))));
}
- (NSComparisonResult)comparePosition:(UITextPosition*)a toPosition:(UITextPosition*)b
{
    const int i = indexOf(a), k = indexOf(b);
    return i < k ? NSOrderedAscending : i > k ? NSOrderedDescending : NSOrderedSame;
}
- (NSInteger)offsetFromPosition:(UITextPosition*)a toPosition:(UITextPosition*)b
{
    Snapshot s;
    if (!snapshot(s))
        return 0;
    const NSInteger n = toUtf16Index(s.text, indexOf(b)) - toUtf16Index(s.text, indexOf(a));
    wipe(s.text);
    return n;
}
- (UITextPosition*)positionWithinRange:(UITextRange*)range farthestInDirection:(UITextLayoutDirection)direction
{
    return direction == UITextLayoutDirectionLeft || direction == UITextLayoutDirectionUp ? range.start : range.end;
}
- (UITextRange*)characterRangeByExtendingPosition:(UITextPosition*)p inDirection:(UITextLayoutDirection)direction
{
    const int i = indexOf(p), n = [self length];
    return direction == UITextLayoutDirectionLeft || direction == UITextLayoutDirectionUp ? rangeOf(0, i) : rangeOf(i, n);
}
- (NSWritingDirection)baseWritingDirectionForPosition:(UITextPosition*)p inDirection:(UITextStorageDirection)d { return NSWritingDirectionNatural; }
- (void)setBaseWritingDirection:(NSWritingDirection)w forRange:(UITextRange*)r {}

- (CGRect)rectFrom:(int)from to:(int)to
{
    const CGSize all = self.superview.bounds.size;
    const double sx = g_windowW > 0 ? all.width / g_windowW : 1, sy = g_windowH > 0 ? all.height / g_windowH : 1;
    const gmtextinput::Rect r = windowRect(from, to);
    return CGRectMake(r.x * sx - self.frame.origin.x, r.y * sy - self.frame.origin.y, std::max(1.0, r.w * sx), r.h * sy);
}
- (CGRect)firstRectForRange:(UITextRange*)range { return [self rectFrom:indexOf(range.start) to:indexOf(range.end)]; }
- (CGRect)caretRectForPosition:(UITextPosition*)p { return [self rectFrom:indexOf(p) to:indexOf(p)]; }
- (NSArray<UITextSelectionRect*>*)selectionRectsForRange:(UITextRange*)range { return @[]; } // the game draws it
- (UITextPosition*)closestPositionToPoint:(CGPoint)p
{
    const CGSize all = self.superview.bounds.size;
    if (all.width <= 0 || all.height <= 0)
        return positionAt(0);
    return positionAt(windowIndex((p.x + self.frame.origin.x) * g_windowW / all.width, (p.y + self.frame.origin.y) * g_windowH / all.height));
}
- (UITextPosition*)closestPositionToPoint:(CGPoint)p withinRange:(UITextRange*)range
{
    const int i = indexOf([self closestPositionToPoint:p]);
    return positionAt(std::clamp(i, indexOf(range.start), indexOf(range.end)));
}
- (UITextRange*)characterRangeAtPoint:(CGPoint)p
{
    const int i = indexOf([self closestPositionToPoint:p]);
    return rangeOf(i, std::min(i + 1, [self length]));
}

// ---------------------------------------------------------------------------------------------------------------------
// Keyboards with real keys
// ---------------------------------------------------------------------------------------------------------------------
- (NSArray<UIKeyCommand*>*)keyCommands
{
    Snapshot s;
    const bool composing = snapshot(s) && s.composing;
    wipe(s.text);
    if (composing) // the keys are the input method's
        return @[];
    static NSArray<UIKeyCommand*>* all = [] {
        NSMutableArray* list = [NSMutableArray array];
        const UIKeyModifierFlags shift = UIKeyModifierShift, word = UIKeyModifierAlternate, line = UIKeyModifierCommand;
        const auto add = [&](NSString* input, UIKeyModifierFlags flags) {
            UIKeyCommand* c = [UIKeyCommand keyCommandWithInput:input modifierFlags:flags action:@selector(gmKey:)];
            c.wantsPriorityOverSystemBehavior = YES;
            [list addObject:c];
        };
        for (NSString* key in @[UIKeyInputLeftArrow, UIKeyInputRightArrow, UIKeyInputUpArrow, UIKeyInputDownArrow])
            for (const UIKeyModifierFlags f : {UIKeyModifierFlags(0), word, line})
            {
                add(key, f);
                add(key, f | shift);
            }
        for (NSString* key in @[UIKeyInputHome, UIKeyInputEnd, UIKeyInputPageUp, UIKeyInputPageDown])
        {
            add(key, 0);
            add(key, shift);
        }
        add(UIKeyInputEscape, 0);
        add(@"\t", 0);
        add(@"\t", shift);
        add(@"\b", word);
        add(@"\b", line);
        add(@"z", line);
        add(@"z", line | shift);
        return [list copy];
    }();
    return all;
}
- (void)gmKey:(UIKeyCommand*)c
{
    struct Entry
    {
        NSString* input;
        int key;
    };
    const Entry entries[] = {{UIKeyInputLeftArrow, KeyLeft}, {UIKeyInputRightArrow, KeyRight}, {UIKeyInputUpArrow, KeyUp}, {UIKeyInputDownArrow, KeyDown}, {UIKeyInputHome, KeyHome}, {UIKeyInputEnd, KeyEnd},
                             {UIKeyInputPageUp, KeyPageUp}, {UIKeyInputPageDown, KeyPageDown}, {UIKeyInputEscape, KeyEscape}, {@"\t", KeyTab}, {@"\b", KeyBack}, {@"z", 'Z'}};
    const UIKeyModifierFlags f = c.modifierFlags;
    const int modifiers = (f & UIKeyModifierShift ? kShift : 0) | (f & UIKeyModifierAlternate ? kAlt : 0) | (f & UIKeyModifierCommand ? kCmd : 0);
    for (const Entry& e : entries)
        if ([c.input isEqualToString:e.input])
        {
            Cmd cmd = Cmd::Left;
            bool extend = false;
            if (commandFor(e.key, modifiers, true, cmd, extend))
                hardCommand(cmd, extend);
            return;
        }
}
- (BOOL)canPerformAction:(SEL)action withSender:(id)sender
{
    if (action == @selector(paste:))
        return !g_options.option[ReadOnly] && UIPasteboard.generalPasteboard.hasStrings;
    if (action == @selector(copy:) || action == @selector(cut:))
        return !g_options.option[Password] && !self.selectedTextRange.isEmpty;
    return action == @selector(selectAll:) || action == @selector(gmKey:);
}
- (void)copy:(id)sender { hardCommand(Cmd::Copy, false); }
- (void)cut:(id)sender { hardCommand(Cmd::Cut, false); }
- (void)paste:(id)sender { hardCommand(Cmd::Paste, false); }
- (void)selectAll:(id)sender { hardCommand(Cmd::SelectAll, false); }

- (void)keyboardMoves:(NSNotification*)n
{
    UIView* game = self.superview ? self.superview : gameView();
    if (!game.window)
        return;
    const CGRect k = [game convertRect:[n.userInfo[UIKeyboardFrameEndUserInfoKey] CGRectValue] fromCoordinateSpace:game.window.screen.coordinateSpace];
    const CGRect over = CGRectIntersection(k, game.bounds);
    // a small keyboard that floats, or the bar of a real one, covers nothing from below
    const bool below = !CGRectIsNull(over) && over.size.height > 0 && CGRectGetMaxY(k) >= CGRectGetMaxY(game.bounds) - 1;
    const double h = below ? over.size.height * (g_windowH > 0 ? g_windowH / game.bounds.size.height : game.window.screen.scale) : 0;
    keyboardChanged(h > 0, h);
}

@end

namespace gmtextinput::platform
{

namespace
{

void keepOptions(const Snapshot& s)
{
    std::copy(std::begin(s.option), std::end(s.option), std::begin(g_options.option));
    g_windowW = s.windowW;
    g_windowH = s.windowH;
}

void tell(const Snapshot& s, unsigned dirty)
{
    if (s.anchor != s.caret)
        g_selected = now();
    if (dirty & (kText | kComposition | kForce))
    {
        [g_view.inputDelegate textWillChange:g_view];
        [g_view.inputDelegate textDidChange:g_view];
    }
    if (dirty & (kText | kSelection | kComposition | kForce))
    {
        [g_view.inputDelegate selectionWillChange:g_view];
        [g_view.inputDelegate selectionDidChange:g_view];
    }
}

void put()
{
    Snapshot s;
    if (!snapshot(s) || !g_view.superview)
        return;
    wipe(s.text);
    g_windowW = s.windowW;
    g_windowH = s.windowH;
    const CGSize all = g_view.superview.bounds.size;
    if (s.windowW <= 0 || s.windowH <= 0)
        return;
    const double sx = all.width / s.windowW, sy = all.height / s.windowH;
    g_view.frame = CGRectMake(s.place.x * sx, s.place.y * sy, std::max(1.0, s.place.w * sx), std::max(1.0, s.place.h * sy));
}

} // namespace

int focus(const Snapshot& s)
{
    int result = Failed;
    onMain([&] {
        UIView* game = gameView();
        if (!game)
            return;
        if (!g_view)
        {
            g_view = [[GMTextInputField alloc] initWithFrame:CGRectMake(0, 0, 1, 1)];
            [NSNotificationCenter.defaultCenter addObserver:g_view selector:@selector(keyboardMoves:) name:UIKeyboardWillChangeFrameNotification object:nil];
        }
        if (g_view.superview != game)
            [game addSubview:g_view];
        const bool again = g_active && g_view.isFirstResponder;
        g_active = true;
        keepOptions(s);
        put();
        if (again)
        {
            tell(s, kText | kSelection);
            [g_view reloadInputViews];
        }
        else if (!g_options.option[ReadOnly])
            [g_view becomeFirstResponder];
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
        g_leaving = true;
        [g_view resignFirstResponder];
        g_leaving = false;
    });
}

void changed(const Snapshot& s, unsigned dirty)
{
    onMain([&] {
        if (!g_active)
            return;
        tell(s, dirty);
        if (dirty & kOptions)
        {
            keepOptions(s);
            [g_view reloadInputViews];
        }
    });
}

void moved() { onMain(put); }
void cancelComposition(bool) { onMain([] { tell({}, kText | kSelection); }); }

int copy(const Str& text)
{
    onMain([&] { UIPasteboard.generalPasteboard.string = toNS(text); });
    return Ok;
}

int paste()
{
    Str s;
    onMain([&] {
        if (NSString* t = UIPasteboard.generalPasteboard.string)
            s = fromNS(t);
    });
    if (!s.empty())
        typed(s);
    return Ok;
}

int showKeyboard(bool show)
{
    onMain([=] {
        if (!g_active)
            return;
        g_leaving = true;
        if (show)
            [g_view becomeFirstResponder];
        else
            [g_view resignFirstResponder];
        g_leaving = false;
    });
    return Ok;
}

int emojiPicker() { return NotSupported; } // the keyboard has its own

void info(Info& out)
{
    out.backend = "UITextInput";
    out.composes = out.blocksKeys = out.virtualKeyboard = out.autofill = true;
    onMain([&] {
        NSString* language = g_view.isFirstResponder ? g_view.textInputMode.primaryLanguage : UITextInputMode.activeInputModes.firstObject.primaryLanguage;
        if (language)
            out.method = language.UTF8String;
    });
}

int simulateText(const Str& text)
{
    onMain([&] {
        [toNS(text) enumerateSubstringsInRange:NSMakeRange(0, toNS(text).length) options:NSStringEnumerationByComposedCharacterSequences
                                    usingBlock:^(NSString* letter, NSRange, NSRange, BOOL*) { [g_view insertText:letter]; }];
    });
    return Ok;
}

int simulateCompose(const Str& text, int caret, const std::vector<Clause>&, bool commit) // keyboards tell no clauses
{
    onMain([&] {
        if (commit)
            [g_view insertText:toNS(text)];
        else
            [g_view setMarkedText:toNS(text) selectedRange:NSMakeRange(static_cast<NSUInteger>(toUtf16Index(text, caret)), 0)];
    });
    return Ok;
}

int simulateKey(int key, int modifiers)
{
    Cmd cmd = Cmd::Left;
    bool extend = false;
    if (!commandFor(key, modifiers, true, cmd, extend))
        return InvalidArgument;
    onMain([&] {
        if (key == KeyEnter)
            [g_view insertText:@"\n"];
        else
            hardCommand(cmd, extend);
    });
    return Ok;
}

void shutdown()
{
    blur();
    onMain([] { [g_view removeFromSuperview]; });
}

}
