#include "Input.h"
#include <Carbon/Carbon.h>
#include <array>
#include <set>
#include <cmath>
#include <algorithm>

namespace {
// Indexed by Quartz keycode, including the two sides of each modifier.
constexpr std::array<int,128> keys = {
 'A','S','D','F','H','G','Z','X','C','V',226,'B','Q','W','E','R',
 'Y','T','1','2','3','4','6','5',187,'9','7',189,'8','0',221,'O',
 'U',219,'I','P',13,'L','J',222,'K',186,220,188,191,'N','M',190,
 9,32,192,8,0,27,92,91,160,20,164,162,161,165,163,0,
 128,110,0,106,0,107,0,12,0,0,0,111,0,0,109,129,
 130,0,96,97,98,99,100,101,102,103,131,104,105,0,0,0,
 116,117,118,114,119,120,0,122,0,124,127,125,0,121,0,123,
 0,126,45,36,33,46,115,35,113,34,112,37,39,40,38,0
};
constexpr int64_t tag = 0x464C494E;
constexpr int buttons[] = {1,3,2,4,5};
CGEventFlags flag(int code) {
    switch(code) {
        case 160: case 161: return kCGEventFlagMaskShift;
        case 162: case 163: return kCGEventFlagMaskControl;
        case 164: case 165: return kCGEventFlagMaskAlternate;
        case 91: case 92: return kCGEventFlagMaskCommand;
        default: return 0;
    }
}
std::set<int> heldKeys, heldButtons, modifiers;
CFMachPortRef tap = nullptr;
CFRunLoopSourceRef source = nullptr;
FlintCallback handler = nullptr;

CGEventRef receive(CGEventTapProxy, CGEventType type, CGEventRef event, void*) {
    if (!handler) return event;
    if (type == kCGEventTapDisabledByTimeout || type == kCGEventTapDisabledByUserInput) {
        handler(LostEventKind,0,false,0,0,0);
        return event;
    }
    if (!event || CGEventGetIntegerValueField(event,kCGEventSourceUserData)==tag) return event;
    auto p = CGEventGetLocation(event);
    int x = std::lround(p.x), y = std::lround(p.y);
    if (type == kCGEventKeyUp || type == kCGEventKeyDown || type == kCGEventFlagsChanged) {
        int key = flintKey(CGEventGetIntegerValueField(event,kCGKeyboardEventKeycode));
        if (!key || (key>=119 && key<=121)) return event;
        bool down = type == kCGEventKeyDown;
        if (type == kCGEventFlagsChanged) {
            if (!flag(key)) return event;
            down = (CGEventGetFlags(event)&flag(key)) && !modifiers.contains(key);
            if (down) modifiers.insert(key); else modifiers.erase(key);
        } else if (CGEventGetIntegerValueField(event,kCGKeyboardEventAutorepeat)) return event;
        handler(KeyEventKind,key,down,x,y,0);
    } else if (type == kCGEventScrollWheel) {
        for (int axis=0;axis<2;++axis) {
            auto delta = CGEventGetIntegerValueField(event,axis ? kCGScrollWheelEventDeltaAxis2 : kCGScrollWheelEventDeltaAxis1);
            if (delta) handler(WheelEventKind,axis,false,x,y,std::clamp<int64_t>(delta,-1000,1000)*(axis ? -120 : 120));
        }
    } else if (type == kCGEventMouseMoved || type == kCGEventLeftMouseDragged ||
               type == kCGEventRightMouseDragged || type == kCGEventOtherMouseDragged) {
        handler(MoveEventKind,0,false,x,y,0);
    } else {
        int b=CGEventGetIntegerValueField(event,kCGMouseEventButtonNumber);
        bool down=type==kCGEventLeftMouseDown || type==kCGEventRightMouseDown || type==kCGEventOtherMouseDown;
        if (b>=0 && b<5) handler(ButtonEventKind,buttons[b],down,x,y,0);
    }
    return event;
}
}
int flintKey(int hardware) { return hardware>=0 && hardware<128 ? keys[hardware] : 0; }
int macKey(int key) {
    if (key==16 || key==17 || key==18) key=160+(key-16)*2;
    auto i=std::find(keys.begin(),keys.end(),key);
    return key && i!=keys.end() ? int(i-keys.begin()) : -1;
}
bool hasAccess() { return CGPreflightPostEventAccess(); }
bool canListen() { return CGPreflightListenEventAccess(); }
void requestAccess(bool listen) {
    if (listen) CGRequestListenEventAccess(); else CGRequestPostEventAccess();
}
void stopListening() {
    handler=nullptr;
    if (source) { CFRunLoopSourceInvalidate(source); CFRelease(source); source=nullptr; }
    if (tap) { CFMachPortInvalidate(tap); CFRelease(tap); tap=nullptr; }
    modifiers.clear();
}
bool listenForInput(FlintCallback callback) {
    if (tap || !callback || !canListen()) return false;
    CGEventMask mask=0;
    for (auto t:{kCGEventKeyDown,kCGEventKeyUp,kCGEventFlagsChanged,kCGEventMouseMoved,
        kCGEventLeftMouseDown,kCGEventLeftMouseUp,kCGEventRightMouseDown,kCGEventRightMouseUp,
        kCGEventOtherMouseDown,kCGEventOtherMouseUp,kCGEventLeftMouseDragged,
        kCGEventRightMouseDragged,kCGEventOtherMouseDragged,kCGEventScrollWheel}) mask |= CGEventMaskBit(t);
    tap=CGEventTapCreate(kCGSessionEventTap,kCGHeadInsertEventTap,kCGEventTapOptionListenOnly,mask,receive,nullptr);
    if (!tap) return false;
    source=CFMachPortCreateRunLoopSource(nullptr,tap,0);
    if (!source) { stopListening(); return false; }
    handler=callback;
    CFRunLoopAddSource(CFRunLoopGetMain(),source,kCFRunLoopCommonModes);
    return true;
}

namespace {
CGEventRef makeEvent(int kind,int code,bool down,CGPoint p,int amount) {
    CGEventRef event=nullptr;
    if (kind==KeyEventKind) {
        int key=macKey(code);
        if (key<0) return nullptr;
        event=CGEventCreateKeyboardEvent(nullptr,key,down);
    } else if (kind==WheelEventKind) {
        int ticks=std::lround(amount/120.0);
        if (!ticks && amount) ticks=amount>0 ? 1 : -1;
        event=CGEventCreateScrollWheelEvent(nullptr,kCGScrollEventUnitLine,2,code ? 0 : ticks,code ? -ticks : 0);
        if (event) CGEventSetLocation(event,p);
    } else if (kind==MoveEventKind || kind==ButtonEventKind) {
        if (kind==MoveEventKind) code=heldButtons.empty() ? 1 : *heldButtons.begin();
        if (code<1 || code>5) return nullptr;
        int b=std::find(std::begin(buttons),std::end(buttons),code)-std::begin(buttons);
        CGEventType type;
        if (kind==MoveEventKind)
            type=heldButtons.empty() ? kCGEventMouseMoved : b==0 ? kCGEventLeftMouseDragged :
                 b==1 ? kCGEventRightMouseDragged : kCGEventOtherMouseDragged;
        else if (b==0) type=down ? kCGEventLeftMouseDown : kCGEventLeftMouseUp;
        else if (b==1) type=down ? kCGEventRightMouseDown : kCGEventRightMouseUp;
        else type=down ? kCGEventOtherMouseDown : kCGEventOtherMouseUp;
        event=CGEventCreateMouseEvent(nullptr,type,p,CGMouseButton(b));
        if (event && kind==ButtonEventKind) CGEventSetIntegerValueField(event,kCGMouseEventClickState,1);
    }
    if (!event) return nullptr;
    CGEventFlags flags=0;
    for (int k:heldKeys) if (kind!=KeyEventKind || k!=code || down) flags |= flag(k);
    if (kind==KeyEventKind && down) flags |= flag(code);
    CGEventSetFlags(event,flags);
    CGEventSetIntegerValueField(event,kCGEventSourceUserData,tag);
    return event;
}
}
bool postInput(int kind,int code,bool down,int x,int y,int amount,bool fixed) {
    CGPoint p=CGPointMake(x,y);
    if (fixed) {
        uint32_t count=0;
        CGDirectDisplayID display;
        if (CGGetDisplaysWithPoint(p,1,&display,&count)!=kCGErrorSuccess || !count) return false;
        if (kind!=MoveEventKind && CGWarpMouseCursorPosition(p)!=kCGErrorSuccess) return false;
    } else if (kind!=KeyEventKind) {
        auto state=CGEventCreate(nullptr);
        if (!state) return false;
        p=CGEventGetLocation(state); CFRelease(state);
    }
    auto event=makeEvent(kind,code,down,p,amount);
    if (!event) return false;
    CGEventPost(kCGHIDEventTap,event);
    CFRelease(event);
    if (kind==KeyEventKind || kind==ButtonEventKind) {
        auto& held=kind==KeyEventKind ? heldKeys : heldButtons;
        if (down) held.insert(code); else held.erase(code);
    }
    return true;
}
void releaseAll() {
    auto k=heldKeys,b=heldButtons;
    for (int key:k) postInput(KeyEventKind,key,false,0,0,0,false);
    for (int button:b) postInput(ButtonEventKind,button,false,0,0,0,false);
    heldKeys.clear(); heldButtons.clear();
}
namespace {
EventHotKeyRef bindings[5]{};
ShortcutCallback callbacks[5]{};
EventHandlerRef installed=nullptr;
OSStatus hotkey(EventHandlerCallRef,EventRef event,void*) {
    EventHotKeyID key{};
    if (GetEventParameter(event,kEventParamDirectObject,typeEventHotKeyID,nullptr,sizeof(key),nullptr,&key)!=noErr ||
        key.signature!=tag || key.id>=5 || !callbacks[key.id]) return eventNotHandledErr;
    callbacks[key.id](key.id,GetEventKind(event)==kEventHotKeyPressed);
    return noErr;
}
}
void unbindShortcut(int slot) {
    if (slot<1 || slot>4) return;
    if (bindings[slot]) UnregisterEventHotKey(bindings[slot]);
    bindings[slot]=nullptr;
    callbacks[slot]=nullptr;
}
bool bindShortcut(int slot,int key,int mods,ShortcutCallback cb) {
    if (slot<1 || slot>4 || macKey(key)<0 || !cb) return false;
    if (!installed) {
        EventTypeSpec types[]={{kEventClassKeyboard,kEventHotKeyPressed},{kEventClassKeyboard,kEventHotKeyReleased}};
        if (InstallApplicationEventHandler(hotkey,2,types,nullptr,&installed)!=noErr) return false;
    }
    unbindShortcut(slot);
    UInt32 flags=(mods&1 ? optionKey:0)|(mods&2 ? controlKey:0)|(mods&4 ? shiftKey:0)|(mods&8 ? cmdKey:0);
    EventHotKeyID id{UInt32(tag),UInt32(slot)};
    if (RegisterEventHotKey(macKey(key),flags,id,GetApplicationEventTarget(),0,&bindings[slot])!=noErr) return false;
    callbacks[slot]=cb;
    return true;
}
