#pragma once
#include "Input.h"
#include <QString>

// Stable virtual-key values used by Flint v1 documents on both platforms.
enum : int {
    VK_BACK=8,VK_TAB=9,VK_RETURN=13,VK_SHIFT=16,VK_CONTROL=17,VK_MENU=18,
    VK_ESCAPE=27,VK_SPACE=32,VK_PRIOR=33,VK_NEXT,VK_END,VK_HOME,VK_LEFT,VK_UP,VK_RIGHT,VK_DOWN,
    VK_INSERT=45,VK_DELETE,VK_LWIN=91,VK_RWIN,VK_DIVIDE=111,VK_F1=112,VK_F6=117,
    VK_F8=119,VK_F9,VK_F10,VK_F24=135,VK_LSHIFT=160,VK_RSHIFT,VK_LCONTROL,VK_RCONTROL,VK_LMENU,VK_RMENU,
    MOD_ALT=1,MOD_CONTROL=2,MOD_SHIFT=4,MOD_WIN=8
};
inline QString macLabel(int key) {
    if ((key>='A' && key<='Z') || (key>='0' && key<='9')) return QString(QChar(key));
    if (key>=VK_F1 && key<=VK_F24) return QString("F%1").arg(key-VK_F1+1);
    switch(key) {
        case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL: return "Control";
        case VK_LWIN: case VK_RWIN: return "Command";
        case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT: return "Shift";
        case VK_MENU: case VK_LMENU: case VK_RMENU: return "Option";
        case VK_RETURN:return "Return"; case VK_ESCAPE:return "Escape";
        case VK_SPACE:return "Space"; case VK_BACK:return "Backspace";
        case VK_TAB:return "Tab"; case VK_DELETE:return "Delete";
        case VK_LEFT:return "Left"; case VK_RIGHT:return "Right";
        case VK_UP:return "Up"; case VK_DOWN:return "Down";
        default:return QString("Key %1").arg(key);
    }
}
