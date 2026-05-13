#include "Globe.h"

#include "Embedded.h"
#include "GeoMath.h"
#include "Shader.h"

#include <cmath>
#include <cstdio>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace furberus {

namespace {

struct V {
    glm::vec3 pos;
    glm::vec3 nrm;
    glm::vec2 uv;
};

void buildSphere(int nLat, int nLon, std::vector<V>& verts, std::vector<unsigned int>& idx) {
    verts.clear();
    idx.clear();
    verts.reserve((nLat + 1) * (nLon + 1));
    for (int i = 0; i <= nLat; ++i) {
        double v = double(i) / nLat;
        double lat = (v - 0.5) * PI;
        for (int j = 0; j <= nLon; ++j) {
            double u = double(j) / nLon;
            double lon = (u - 0.5) * 2.0 * PI;
            glm::dvec3 p = latLonToEcef(lat, lon, 1.0);
            V vtx;
            vtx.pos = glm::vec3(p);
            vtx.nrm = glm::vec3(p);
            vtx.uv = glm::vec2(float(u), float(1.0 - v));
            verts.push_back(vtx);
        }
    }
    idx.reserve(nLat * nLon * 6);
    int stride = nLon + 1;
    for (int i = 0; i < nLat; ++i) {
        for (int j = 0; j < nLon; ++j) {
            unsigned int i0 = i * stride + j;
            unsigned int i1 = i0 + 1;
            unsigned int i2 = i0 + stride;
            unsigned int i3 = i2 + 1;
            idx.push_back(i0);
            idx.push_back(i1);
            idx.push_back(i2);
            idx.push_back(i2);
            idx.push_back(i1);
            idx.push_back(i3);
        }
    }
}

}

Globe::~Globe() {
    if (ibo) glDeleteBuffers(1, &ibo);
    if (vbo) glDeleteBuffers(1, &vbo);
    if (vao) glDeleteVertexArrays(1, &vao);
    if (tex) glDeleteTextures(1, &tex);
    if (prog) glDeleteProgram(prog);
}

bool Globe::init() {
    prog = loadShaderProgramFromMemory(furberus_shader_globe_vert,
                                       furberus_shader_globe_vert_size,
                                       furberus_shader_globe_frag,
                                       furberus_shader_globe_frag_size,
                                       "globe");
    if (!prog) return false;
    uMVPLoc = glGetUniformLocation(prog, "uMVP");
    uEarthLoc = glGetUniformLocation(prog, "uEarth");
    uSunDirLoc = glGetUniformLocation(prog, "uSunDir");

    std::vector<V> verts;
    std::vector<unsigned int> idx;
    buildSphere(64, 128, verts, idx);
    indexCount = static_cast<GLsizei>(idx.size());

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
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, uv));

    glBindVertexArray(0);

    // Decode Blue Marble texture from the embedded JPG.
    int w = 0, h = 0, comp = 0;
    stbi_set_flip_vertically_on_load(false);
    unsigned char* data = stbi_load_from_memory(
        furberus_earth_jpg,
        static_cast<int>(furberus_earth_jpg_size),
        &w, &h, &comp, 3);
    if (!data) {
        std::fprintf(stderr, "Failed to decode embedded Earth texture: %s\n",
                     stbi_failure_reason());
        // Still return true; render with a fallback gradient.
    }
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    if (data) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        stbi_image_free(data);
    } else {
        // 2x2 magenta-ish fallback so the missing texture is obvious.
        unsigned char fallback[] = {
            80, 80, 200,  80, 80, 200,
            80, 80, 200,  80, 80, 200
        };
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 2, 2, 0, GL_RGB, GL_UNSIGNED_BYTE, fallback);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }

    return true;
}

void Globe::draw(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& sunDir) {
    if (!prog || !vao) return;
    glm::mat4 mvp = proj * view;

    glUseProgram(prog);
    glUniformMatrix4fv(uMVPLoc, 1, GL_FALSE, &mvp[0][0]);
    glUniform1i(uEarthLoc, 0);
    glUniform3f(uSunDirLoc, sunDir.x, sunDir.y, sunDir.z);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);

    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

}
