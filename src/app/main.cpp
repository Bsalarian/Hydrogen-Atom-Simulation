#include "app/app.h"
#include "app/callbacks.h"
#include "gfx/engine.h"

#include <GLFW/glfw3.h>
#include <iostream>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

namespace {

constexpr int   kDefaultWidth  = 1280;
constexpr int   kDefaultHeight = 720;
constexpr float kParticleScale = 0.05f;

App gApp;

void mainLoopIteration() {
    glfwPollEvents();

    const double now = glfwGetTime();
    const float dt = std::min(static_cast<float>(now - gApp.lastFrameTime), 0.05f);
    gApp.lastFrameTime = now;


    if (gApp.triggerResample) {
        const bool ok = gApp.particles.sampleWaveFunctionCDF(
            gApp.quantum.n,
            gApp.quantum.l,
            gApp.quantum.m,
            gApp.particleCount
        );
        if (ok) {
            gApp.engine->uploadColors(gApp.particles.particles);
        }
        gApp.triggerResample = false;
    }

    gApp.camera.update();
    gApp.particles.updateProbabilityCurrent(gApp.quantum.m, gApp.flowSpeed * dt);

    FrameUniforms uniforms{};
    uniforms.view       = gApp.camera.viewMatrix();
    uniforms.projection = gApp.engine->projectionMatrix();
    uniforms.lightPos   = gApp.lightPosition;
    uniforms.viewPos    = gApp.camera.position();
    uniforms.cutaway    = gApp.showCrossSection;

    gApp.engine->beginFrame(uniforms);
    gApp.engine->drawParticles(gApp.particles.particles, kParticleScale);
    gApp.engine->endFrame();
}

} // namespace

#ifdef __EMSCRIPTEN__
extern "C" {

EMSCRIPTEN_KEEPALIVE void setN(int n) {
    QuantumNumbers wanted = gApp.quantum;
    wanted.n = n;
    requestQuantumNumbers(gApp, wanted);
}

EMSCRIPTEN_KEEPALIVE void setL(int l) {
    QuantumNumbers wanted = gApp.quantum;
    wanted.l = l;
    requestQuantumNumbers(gApp, wanted);
}

EMSCRIPTEN_KEEPALIVE void setM(int m) {
    QuantumNumbers wanted = gApp.quantum;
    wanted.m = m;
    requestQuantumNumbers(gApp, wanted);
}

EMSCRIPTEN_KEEPALIVE void setCutaway(int state) {
    gApp.showCrossSection = (state != 0);
}

EMSCRIPTEN_KEEPALIVE void setParticleCount(int count) {
    requestParticleCount(gApp, count);
}

EMSCRIPTEN_KEEPALIVE void setSpeed(float speed) {
    requestFlowSpeed(gApp, speed);
}

EMSCRIPTEN_KEEPALIVE int getN() { return gApp.quantum.n; }
EMSCRIPTEN_KEEPALIVE int getL() { return gApp.quantum.l; }
EMSCRIPTEN_KEEPALIVE int getM() { return gApp.quantum.m; }

EMSCRIPTEN_KEEPALIVE void resizeViewport(int width, int height) {
    if (width <= 0 || height <= 0) return;
    gApp.viewportWidth  = width;
    gApp.viewportHeight = height;
    if (gApp.engine && gApp.engine->window) {
        glfwSetWindowSize(gApp.engine->window, width, height);
    }
    glViewport(0, 0, width, height);
}

EMSCRIPTEN_KEEPALIVE void rotateCamera(float dx, float dy) {
    gApp.camera.rotate(dx, dy);
}

EMSCRIPTEN_KEEPALIVE void zoomCamera(float delta) {
    gApp.camera.zoom(delta);
}

} // extern "C"
#endif

int main() {
    gApp.viewportWidth  = kDefaultWidth;
    gApp.viewportHeight = kDefaultHeight;

    const float initialDist = framingDistance(gApp.quantum.n);
    gApp.camera.radius       = initialDist;
    gApp.camera.targetRadius = initialDist;

    gApp.engine = new Engine(
        gApp.viewportWidth,
        gApp.viewportHeight,
        "Hydrogen Orbital"
    );

    if (!gApp.engine->ok()) {
        std::cerr << "[MAIN] Failed to initialize graphics engine.\n";
        delete gApp.engine;
        return 1;
    }

    installInputCallbacks(gApp.engine->window, &gApp);

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(mainLoopIteration, 0, true);
#else
    while (!glfwWindowShouldClose(gApp.engine->window)) {
        mainLoopIteration();
    }
    delete gApp.engine;
#endif

    return 0;
}