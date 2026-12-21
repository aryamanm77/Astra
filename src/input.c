#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "view.h"
#include <string.h>

// One main-thread window owns the GLFW callback chain. GLFW can deliver both
// press and release during one poll. Remember the edge until the UI consumes it.
static GLFWmousebuttonfun rayMouse;
static GLFWkeyfun rayKey;
static bool down, pressed[GLFW_KEY_LAST + 1];
static bool uiSuppressed;
void suppress_ui_input(bool value) {
    uiSuppressed = value;
}
bool can_scale(void) {
    GLFWwindow *window = glfwGetCurrentContext();
    return window &&
           (glfwGetWindowAttrib(window, GLFW_CONTEXT_VERSION_MAJOR) >= 3 ||
            glfwExtensionSupported("GL_ARB_framebuffer_object")) &&
           glfwGetProcAddress("glGenFramebuffers") != NULL;
}
bool can_cache(void) {
    return can_scale() && glfwExtensionSupported("GL_ARB_depth_texture");
}
static void on_button(GLFWwindow *window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
        down = true;
    if (rayMouse)
        rayMouse(window, button, action, mods);
}
static void on_key(GLFWwindow *window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS && key >= 0 && key <= GLFW_KEY_LAST)
        pressed[key] = true;
    if (rayKey)
        rayKey(window, key, scancode, action, mods);
}
void bind_input(void) {
    GLFWwindow *window = glfwGetCurrentContext();
    if (window) {
        rayMouse = glfwSetMouseButtonCallback(window, on_button);
        rayKey = glfwSetKeyCallback(window, on_key);
    }
    Image icon = GenImageColor(64, 64, RGB(0x0c1520));
    if (icon.data) {
        for (int y = 10; y < 53; y++)
            for (int x = 0; x < 64; x++) {
                if (x >= 5 + (y - 10) / 2 && x <= 16 + (y - 10) / 2)
                    ImageDrawPixel(&icon, x, 63 - y, RGB(0x59b5ff));
                if (x <= 59 - (y - 10) / 2 && x >= 48 - (y - 10) / 2)
                    ImageDrawPixel(&icon, x, 63 - y, RGB(0xf0f6fc));
                if ((x - 32) * (x - 32) + (y - 17) * (y - 17) < 32)
                    ImageDrawPixel(&icon, x, 63 - y, RGB(0x4ce2b0));
            }
        SetWindowIcon(icon);
        UnloadImage(icon);
    }
}
bool left_press(void) {
    return !uiSuppressed && (down || IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
}
bool key_press(int key) {
    return (key >= 0 && key <= GLFW_KEY_LAST && pressed[key]) || IsKeyPressed(key);
}
void clear_input(void) {
    down = false;
    memset(pressed, 0, sizeof pressed);
}
