#include "Units.h"

#include "Embedded.h"
#include "GeoMath.h"
#include "Shader.h"

#include <cmath>
#include <vector>

namespace furberus {

namespace {

struct V {
    glm::vec3 pos;
    glm::vec3 nrm;
};

void buildCone(float radius, float height, int slices,
               std::vector<V>& verts, std::vector<unsigned int>& idx) {
    verts.clear();
    idx.clear();

    // Side vertices (one per slice, duplicated for proper normals).
    glm::vec3 apex(0.0f, height, 0.0f);
    for (int i = 0; i < slices; ++i) {
        float a0 = (float)i / slices * 2.0f * (float)PI;
        float a1 = (float)(i + 1) / slices * 2.0f * (float)PI;
        glm::vec3 p0(radius * std::cos(a0), 0.0f, radius * std::sin(a0));
        glm::vec3 p1(radius * std::cos(a1), 0.0f, radius * std::sin(a1));
        glm::vec3 n = glm::normalize(glm::cross(p1 - p0, apex - p0));
        unsigned int base = (unsigned int)verts.size();
        verts.push_back({apex, n});
        verts.push_back({p0, n});
        verts.push_back({p1, n});
        idx.push_back(base);
        idx.push_back(base + 1);
        idx.push_back(base + 2);
    }
    // Base disc (normal pointing down).
    unsigned int center = (unsigned int)verts.size();
    verts.push_back({glm::vec3(0.0f), glm::vec3(0.0f, -1.0f, 0.0f)});
    unsigned int ringStart = (unsigned int)verts.size();
    for (int i = 0; i < slices; ++i) {
        float a = (float)i / slices * 2.0f * (float)PI;
        verts.push_back({{radius * std::cos(a), 0.0f, radius * std::sin(a)},
                         glm::vec3(0.0f, -1.0f, 0.0f)});
    }
    for (int i = 0; i < slices; ++i) {
        unsigned int a = ringStart + i;
        unsigned int b = ringStart + (i + 1) % slices;
        idx.push_back(center);
        idx.push_back(b);
        idx.push_back(a);
    }
}

void buildCube(float edge, std::vector<V>& verts, std::vector<unsigned int>& idx) {
    verts.clear();
    idx.clear();
    float h = edge * 0.5f;
    struct Face { glm::vec3 n; glm::vec3 a, b, c, d; };
    Face faces[6] = {
        {{ 0, 0, 1}, {-h,-h, h}, { h,-h, h}, { h, h, h}, {-h, h, h}},
        {{ 0, 0,-1}, { h,-h,-h}, {-h,-h,-h}, {-h, h,-h}, { h, h,-h}},
        {{ 1, 0, 0}, { h,-h, h}, { h,-h,-h}, { h, h,-h}, { h, h, h}},
        {{-1, 0, 0}, {-h,-h,-h}, {-h,-h, h}, {-h, h, h}, {-h, h,-h}},
        {{ 0, 1, 0}, {-h, h, h}, { h, h, h}, { h, h,-h}, {-h, h,-h}},
        {{ 0,-1, 0}, {-h,-h,-h}, { h,-h,-h}, { h,-h, h}, {-h,-h, h}},
    };
    for (auto& f : faces) {
        unsigned int base = (unsigned int)verts.size();
        verts.push_back({f.a, f.n});
        verts.push_back({f.b, f.n});
        verts.push_back({f.c, f.n});
        verts.push_back({f.d, f.n});
        idx.push_back(base);
        idx.push_back(base + 1);
        idx.push_back(base + 2);
        idx.push_back(base);
        idx.push_back(base + 2);
        idx.push_back(base + 3);
    }
}

void uploadMesh(const std::vector<V>& verts, const std::vector<unsigned int>& idx,
                GLuint& vao, GLuint& vbo, GLuint& ibo, GLsizei& count) {
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(V), verts.data(), GL_STATIC_DRAW);
    glGenBuffers(1, &ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned int), idx.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, pos));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, nrm));
    glBindVertexArray(0);
    count = (GLsizei)idx.size();
}

}

UnitMeshes::~UnitMeshes() {
    if (coneIbo) glDeleteBuffers(1, &coneIbo);
    if (coneVbo) glDeleteBuffers(1, &coneVbo);
    if (coneVao) glDeleteVertexArrays(1, &coneVao);
    if (cubeIbo) glDeleteBuffers(1, &cubeIbo);
    if (cubeVbo) glDeleteBuffers(1, &cubeVbo);
    if (cubeVao) glDeleteVertexArrays(1, &cubeVao);
    if (prog) glDeleteProgram(prog);
}

bool UnitMeshes::init() {
    prog = loadShaderProgramFromMemory(furberus_shader_unit_vert,
                                       furberus_shader_unit_vert_size,
                                       furberus_shader_unit_frag,
                                       furberus_shader_unit_frag_size,
                                       "unit");
    if (!prog) return false;
    uMVPLoc = glGetUniformLocation(prog, "uMVP");
    uModelLoc = glGetUniformLocation(prog, "uModel");
    uColorLoc = glGetUniformLocation(prog, "uColor");
    uSunDirLoc = glGetUniformLocation(prog, "uSunDir");

    std::vector<V> v;
    std::vector<unsigned int> i;
    buildCone(0.008f, 0.025f, 16, v, i);
    uploadMesh(v, i, coneVao, coneVbo, coneIbo, coneCount);
    buildCube(0.014f, v, i);
    uploadMesh(v, i, cubeVao, cubeVbo, cubeIbo, cubeCount);
    return true;
}

glm::mat4 UnitMeshes::surfaceFrame(double latRad, double lonRad, float surfaceLift) {
    glm::dvec3 p = latLonToEcef(latRad, lonRad, 1.0);
    glm::vec3 pos(p);
    glm::vec3 up = glm::normalize(pos);
    glm::vec3 ref = (std::abs(up.y) < 0.99f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
    glm::vec3 right = glm::normalize(glm::cross(ref, up));
    glm::vec3 fwd = glm::cross(up, right);
    glm::mat4 m(1.0f);
    m[0] = glm::vec4(right, 0.0f);
    m[1] = glm::vec4(up, 0.0f);
    m[2] = glm::vec4(fwd, 0.0f);
    m[3] = glm::vec4(pos + up * surfaceLift, 1.0f);
    return m;
}

void UnitMeshes::drawMesh(GLuint vao, GLsizei count, const glm::mat4& view, const glm::mat4& proj,
                          const glm::mat4& model, const glm::vec4& color, const glm::vec3& sunDir) {
    glm::mat4 mvp = proj * view * model;
    glUseProgram(prog);
    glUniformMatrix4fv(uMVPLoc, 1, GL_FALSE, &mvp[0][0]);
    glUniformMatrix4fv(uModelLoc, 1, GL_FALSE, &model[0][0]);
    glUniform4f(uColorLoc, color.r, color.g, color.b, color.a);
    glUniform3f(uSunDirLoc, sunDir.x, sunDir.y, sunDir.z);
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void UnitMeshes::drawCone(const glm::mat4& view, const glm::mat4& proj, const glm::mat4& model,
                          const glm::vec4& color, const glm::vec3& sunDir) {
    drawMesh(coneVao, coneCount, view, proj, model, color, sunDir);
}

void UnitMeshes::drawCube(const glm::mat4& view, const glm::mat4& proj, const glm::mat4& model,
                          const glm::vec4& color, const glm::vec3& sunDir) {
    drawMesh(cubeVao, cubeCount, view, proj, model, color, sunDir);
}

}
