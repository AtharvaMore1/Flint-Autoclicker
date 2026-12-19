#pragma once
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
// Key codes stored on disk are Windows virtual keys. Quartz uses hardware codes.
int flintKey(int hardware);
int macKey(int key);
bool hasAccess(void);
bool canListen(void);
void requestAccess(bool listen);
enum { KeyEventKind=1, ButtonEventKind, MoveEventKind, WheelEventKind, LostEventKind };
typedef void (*FlintCallback)(int kind,int code,bool down,int x,int y,int amount);
bool listenForInput(FlintCallback callback);
void stopListening(void);
bool postInput(int kind,int code,bool down,int x,int y,int amount,bool fixed);
void releaseAll(void);
typedef void (*ShortcutCallback)(int slot,bool down);
bool bindShortcut(int slot,int key,int modifiers,ShortcutCallback callback);
void unbindShortcut(int slot);
#ifdef __cplusplus
}
#endif
