#include "app/app.h"
#include "app/callbacks.h"
#include "gfx/engine.h"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <iostream>
#include <memory>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

namespace {

App gApp;

void mainLoopIteration() {
  glfwPollEvents();

  int fbWidth = gApp.viewportWidth;
  int fbHeight = gApp.viewportHeight;
  glfwGetFramebufferSize(gApp.engine->window(), &fbWidth, &fbHeight);
    const float aspect = (fbHeight > 0)
        ? static_cast<float>(fbWidth) / static_cast<float>(fbHeight)
        : 1.0f;

    gApp.engine->beginFrame(gApp.camera.viewMatrix(), gApp.camera.projMatrix(aspect));
    gApp.engine->endFrame();
}

}

int main() {
    gApp.engine = std::make_unique<Engine>(
        gApp.viewportWidth,
        gApp.viewportHeight,
        "Quantum Electron Cloud"
    );

    if (!gApp.engine->window()) {
        std::cerr << "[MAIN] Failed to initialize graphics engine.\n";
        return 1;
    }

    installInputCallbacks(gApp.engine->window(), gApp);
    updateWindowTitle(gApp);

    while (!gApp.engine->shouldClose()) {
        mainLoopIteration();
    }

    return 0;
}