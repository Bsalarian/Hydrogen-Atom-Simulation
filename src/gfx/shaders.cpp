// gfx/shaders.cpp
#include "gfx/shaders.h"
#include <iostream>

const char* const VERT_SPHERE_BODY = R"glsl(
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aInstancePos;
layout(location = 3) in vec3 aInstanceColor;

uniform mat4 view;
uniform mat4 projection;
uniform float uScale;

out vec3 fragPos;
out vec3 fragNormal;
out vec3 particleColor;

void main() {
    vec3 worldPos = (aPos * uScale) + aInstancePos;
    fragPos       = worldPos;
    fragNormal    = aNormal;
    particleColor = aInstanceColor;
    gl_Position   = projection * view * vec4(worldPos, 1.0);
}
)glsl";

const char* const FRAG_SPHERE_BODY = R"glsl(
in vec3 fragPos;
in vec3 fragNormal;
in vec3 particleColor;

uniform vec3 lightPos;
uniform vec3 viewPos;
uniform bool uCutaway;

out vec4 fragColor;

void main() {
    if (uCutaway && fragPos.x > 0.0) discard;

    vec3 N = normalize(fragNormal);
    vec3 V = normalize(viewPos - fragPos);

    // Camera-attached key light (slightly above camera) so back-angles never go dark
    vec3 keyPos = viewPos + vec3(0.0, 25.0, 0.0);
    vec3 L = normalize(keyPos - fragPos);

    float ndotl = dot(N, L);

    // 3-band cel shading with soft anti-aliased steps
    float shade = 0.45;
    shade += 0.30 * smoothstep(-0.05, 0.05, ndotl);
    shade += 0.25 * smoothstep(0.55, 0.65, ndotl);

    // Crisp dark silhouette outline to separate overlapping shells
    float ndotv = max(dot(N, V), 0.0);
    float outline = smoothstep(0.22, 0.32, ndotv);

    // Highlight the cutaway cross-section plane so nodal rings pop
    float sliceGlow = (uCutaway && fragPos.x > -0.25) ? 0.25 : 0.0;

    vec3 color = particleColor * shade * outline + vec3(sliceGlow);
    fragColor = vec4(color, 1.0);
}
)glsl";

static GLuint compileShader(GLenum type, const char* body) {
    const char* sources[2] = { GLSL_VERSION, body };
    GLuint s = glCreateShader(type);
    glShaderSource(s, 2, sources, nullptr);
    glCompileShader(s);

    GLint ok = GL_FALSE;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        std::cerr << "[SHADER] " << (type == GL_VERTEX_SHADER ? "vertex" : "fragment")
                  << " compile failed:\n" << log << "\n";
        glDeleteShader(s);
        return 0;
    }
    return s;
}

GLuint buildProgram(const char* vertBody, const char* fragBody) {
    GLuint vs = compileShader(GL_VERTEX_SHADER, vertBody);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragBody);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return 0;
    }

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = GL_FALSE;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
        std::cerr << "[SHADER] link failed:\n" << log << "\n";
        glDeleteProgram(prog);
        return 0;
    }
    return prog;
}
