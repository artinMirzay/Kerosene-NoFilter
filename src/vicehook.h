// The three ViceHook SDK declarations used here (ACDevkit/vicehook sdk/inc/main.h, MIT).
#pragma once
#include <windows.h>
using KeyboardHandler = void (*)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);
#ifndef NF_TEST_HOST
extern "C" __declspec(dllimport) void* getGameBase();
extern "C" __declspec(dllimport) void keyboardHandlerRegister(KeyboardHandler);
extern "C" __declspec(dllimport) void keyboardHandlerUnregister(KeyboardHandler);
#endif
