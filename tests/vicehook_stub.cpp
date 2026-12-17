// Test host only. Never copy this DLL into a mods folder.
#define NF_TEST_HOST
#include "vicehook.h"
#include <cassert>
static KeyboardHandler callback;
static void* game;
extern "C" {
__declspec(dllexport) void setImage(void* p) { game = p; }
__declspec(dllexport) void* getGameBase() { return game; }
__declspec(dllexport) void keyboardHandlerRegister(KeyboardHandler fn) {
    assert(!callback);
    callback = fn;
}
__declspec(dllexport) void keyboardHandlerUnregister(KeyboardHandler fn) {
    assert(callback == fn);
    callback = nullptr;
}
__declspec(dllexport) bool registered() { return callback != nullptr; }
__declspec(dllexport) void press(unsigned key, bool repeat, bool up) {
    assert(callback);
    callback(key, 1, 0, 0, 0, repeat, up);
}
}
