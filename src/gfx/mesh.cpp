#include "gfx/mesh.h"
#include "gfx/gl.h"
#include <glm/glm.hpp>
#include <algorithm>
#include <vector>
#include <cmath>
#include <map>
#include <cstdint>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Mesh buildSphereMesh(float radius, int stacks, int sectors){
    std::vector<float> verts; std::vector<unsigned int> idx;
    for (int i = 0; i <= stacks; ++i) {
        float phi = (float)M_PI * i / stacks;       
        for (int j = 0; j <= sectors; ++j) {
            float theta = 2.0f * (float)M_PI * j / sectors; 
            float x = std::sin(phi) * std::cos(theta);
            float y = std::cos(phi);
            float z = std::sin(phi) * std::sin(theta);
            verts.push_back(x * radius); verts.push_back(y * radius); verts.push_back(z * radius);
            verts.push_back(x); verts.push_back(y); verts.push_back(z);
        }
    }
    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < sectors; ++j) {
            unsigned int a = i * (sectors + 1) + j, b = a + (sectors + 1);
            idx.push_back(a); idx.push_back(b); idx.push_back(a + 1);
            idx.push_back(b); idx.push_back(b + 1); idx.push_back(a + 1);
        }
    }
    Mesh mesh; mesh.indexCount = (int)idx.size();
    glGenVertexArrays(1, &mesh.vao); glGenBuffers(1, &mesh.vbo); glGenBuffers(1, &mesh.ebo);
    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo); glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.ebo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned int), idx.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);
    glBindVertexArray(0); 

    glCheck("buildSphereMesh");
    return mesh;
}

Mesh buildIcosphereMesh(float radius) {
    const float t = (1.0f + std::sqrt(5.0f)) / 2.0f;

    std::vector<glm::vec3> pos = {
        {-1,  t,  0}, { 1,  t,  0}, {-1, -t,  0}, { 1, -t,  0},
        { 0, -1,  t}, { 0,  1,  t}, { 0, -1, -t}, { 0,  1, -t},
        { t,  0, -1}, { t,  0,  1}, {-t,  0, -1}, {-t,  0,  1}
    };
    for (auto& p : pos) p = glm::normalize(p);

    std::vector<unsigned int> idx = {
        0,11,5,  0,5,1,   0,1,7,   0,7,10,  0,10,11,
        1,5,9,   5,11,4,  11,10,2, 10,7,6,  7,1,8,
        3,9,4,   3,4,2,   3,2,6,   3,6,8,   3,8,9,
        4,9,5,   2,4,11,  6,2,10,  8,6,7,   9,8,1
    };

    // 1 subdivision: 20 faces -> 80 triangles, 42 vertices
    std::map<uint64_t, unsigned int> midpointCache;
    auto getMidpoint = [&](unsigned int a, unsigned int b) -> unsigned int {
        uint64_t key = (uint64_t)std::min(a, b) << 32 | std::max(a, b);
        auto it = midpointCache.find(key);
        if (it != midpointCache.end()) return it->second;

        glm::vec3 mid = glm::normalize((pos[a] + pos[b]) * 0.5f);
        unsigned int newIdx = static_cast<unsigned int>(pos.size());
        pos.push_back(mid);
        midpointCache[key] = newIdx;
        return newIdx;
    };

    std::vector<unsigned int> subIdx;
    subIdx.reserve(idx.size() * 4);
    for (size_t i = 0; i < idx.size(); i += 3) {
        unsigned int v1 = idx[i], v2 = idx[i + 1], v3 = idx[i + 2];
        unsigned int a = getMidpoint(v1, v2);
        unsigned int b = getMidpoint(v2, v3);
        unsigned int c = getMidpoint(v3, v1);
        subIdx.insert(subIdx.end(), {v1,a,c,  v2,b,a,  v3,c,b,  a,b,c});
    }

    std::vector<float> verts;
    verts.reserve(pos.size() * 6);
    for (const auto& n : pos) {
        verts.push_back(n.x * radius); verts.push_back(n.y * radius); verts.push_back(n.z * radius);
        verts.push_back(n.x);          verts.push_back(n.y);          verts.push_back(n.z);
    }

    Mesh mesh;
    mesh.indexCount = static_cast<int>(subIdx.size());
    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);
    glGenBuffers(1, &mesh.ebo);

    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, subIdx.size() * sizeof(unsigned int), subIdx.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    glCheck("buildIcosphereMesh");
    return mesh;
}