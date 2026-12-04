#include "app/callbacks.h"
#include "app/app.h" 
#include <GLFW/glfw3.h>
#include <sstream>

namespace {

App& appFrom(GLFWwindow* window) {
    return *static_cast<App*>(glfwGetWindowUserPointer(window));
}

void updateWindowTitle(GLFWwindow* window, const App& app) {
#ifndef __EMSCRIPTEN__   // desktop only title
    std::ostringstream title;
    title << "Hydrogen Orbital  |  n=" << app.quantum.n
          << "  l=" << app.quantum.l
          << "  m=" << app.quantum.m
          << "  particles=" << app.particleCount
          << "  |  Up/Down: n   Left/Right: l   A/D: m   W/S: particles   Q/E: speed   C: cross-section";
    glfwSetWindowTitle(window, title.str().c_str());
#else
    (void)window; (void)app;   // silence "unused parameter" warnings
#endif
}

// Mouse to Camera

void handleMouseButton(GLFWwindow* window, int button, int action, int /*mods*/) {
    appFrom(window).camera.onMouseButton(button, action, window);
}

void handleCursorMove(GLFWwindow* window, double x, double y) {
    appFrom(window).camera.onMouseMove(x, y);
}

void handleScroll(GLFWwindow* window, double dx, double dy) {
    appFrom(window).camera.onScroll(dx, dy);
}

void handleFramebufferResize(GLFWwindow* /*window*/, int width, int height) {
    glViewport(0, 0, width, height);
}

// Keyboard to app state
void handleKey(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        return;
    }
    // Hold to increase
    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;

    App& app = appFrom(window);
    QuantumNumbers wanted = app.quantum;

    switch (key) {
        case GLFW_KEY_UP:    wanted.n++; break;
        case GLFW_KEY_DOWN:  wanted.n--; break;
        case GLFW_KEY_RIGHT: wanted.l++; break;
        case GLFW_KEY_LEFT:  wanted.l--; break;
        case GLFW_KEY_D:     wanted.m++; break;
        case GLFW_KEY_A:     wanted.m--; break;

        case GLFW_KEY_W: requestParticleCount(app, app.particleCount * 2);  break;
        case GLFW_KEY_S: requestParticleCount(app, app.particleCount / 2);  break;
        case GLFW_KEY_E: requestFlowSpeed(app, app.flowSpeed * 4.0f);       break;
        case GLFW_KEY_Q: requestFlowSpeed(app, app.flowSpeed / 4.0f);       break;
        case GLFW_KEY_C: app.showCrossSection = !app.showCrossSection;      break;

        default: return;   // any other key do nothin
    }

    requestQuantumNumbers(app, wanted);
    updateWindowTitle(window, app);
}

}

void installInputCallbacks(GLFWwindow* window, App* app) {
    glfwSetWindowUserPointer(window, app);
    glfwSetMouseButtonCallback    (window, handleMouseButton);
    glfwSetCursorPosCallback      (window, handleCursorMove);
    glfwSetScrollCallback         (window, handleScroll);
    glfwSetKeyCallback            (window, handleKey);
    glfwSetFramebufferSizeCallback(window, handleFramebufferResize);
    updateWindowTitle(window, *app);
}
