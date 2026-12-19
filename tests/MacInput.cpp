// Exercise event construction without posting into the desktop or requesting access.
#undef NDEBUG
#include <cassert>
#include "../mac/Input.cpp"
int main() {
    for (int i=0;i<128;++i) if (flintKey(i)) assert(macKey(flintKey(i))==i);
    assert(macKey(0)==-1 && macKey(255)==-1 && macKey('A')==0);
    assert(macKey(119)==100 && macKey(121)==109);
    heldKeys.insert(91);
    auto event=makeEvent(KeyEventKind,'C',true,{},0);
    assert(event && CGEventGetFlags(event)&kCGEventFlagMaskCommand);
    assert(CGEventGetIntegerValueField(event,kCGKeyboardEventKeycode)==8);
    CFRelease(event);
    heldKeys.clear();
    heldButtons.insert(1);
    event=makeEvent(MoveEventKind,0,false,{-120,44},0);
    assert(event && CGEventGetType(event)==kCGEventLeftMouseDragged);
    assert(CGEventGetLocation(event).x==-120);
    CFRelease(event);
    event=makeEvent(WheelEventKind,1,false,{},120);
    assert(event && CGEventGetIntegerValueField(event,kCGScrollWheelEventDeltaAxis2)==-1);
    CFRelease(event);
}
