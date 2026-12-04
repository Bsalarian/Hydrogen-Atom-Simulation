#include "app/app.h"
#include "app/callbacks.h"
#include "gfx/engine.h"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <iostream>

namespace {

constexpr int   kDefaultWidth   = 1280;
constexpr int   kDefaultHeight  = 720;
constexpr float kParticleScale  = 0.05f;

App gApp;
double gLastFrameTime = 0.0;

void mainLoopIteration() {
    glfwPollEvents();

    const double now = glfwGetTime();
    const float dt = std::min(static_cast<float>(now - gLastFrameTime), 0.05f);
    gLastFrameTime = now;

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
    gApp.particles.updateProbabilityCurrent(gApp.quantum.m, dt * gApp.flowSpeed);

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

int main() {
    gApp.viewportWidth  = kDefaultWidth;
    gApp.viewportHeight = kDefaultHeight;

    const float initialDist = framingDistance(gApp.quantum.n);
    gApp.camera.radius       = initialDist;
    gApp.camera.targetRadius = initialDist;

    gApp.engine = new Engine(
        gApp.viewportWidth,
        gApp.viewportHeight,
        "Quantum Electron Cloud"
    );

    if (!gApp.engine->ok()) {
        std::cerr << "[MAIN] Failed to initialize graphics engine.\n";
        delete gApp.engine;
        return 1;
    }

    installInputCallbacks(gApp.engine->window, &gApp);

    gLastFrameTime = glfwGetTime();

    while (!glfwWindowShouldClose(gApp.engine->window)) {
        mainLoopIteration();
    }

    delete gApp.engine;
    return 0;
}