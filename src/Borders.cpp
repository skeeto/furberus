#include "Borders.h"

#include "Embedded.h"
#include "GeoMath.h"
#include "Shader.h"

#include <cstdio>
#include <nlohmann/json.hpp>
#include <vector>

namespace furberus {

namespace {

void emitRing(const nlohmann::json& ring, std::vector<glm::vec3>& out) {
    if (!ring.is_array() || ring.size() < 2) return;
    for (size_t i = 0; i + 1 < ring.size(); ++i) {
        const auto& a = ring[i];
        const auto& b = ring[i + 1];
        if (!a.is_array() || a.size() < 2 || !b.is_array() || b.size() < 2) continue;
        double lonA = a[0].get<double>();
        double latA = a[1].get<double>();
        double lonB = b[0].get<double>();
        double latB = b[1].get<double>();
        // Skip antimeridian-crossing segments (visible glitch otherwise).
        if (std::abs(lonB - lonA) > 180.0) continue;
        glm::dvec3 pa = latLonToEcef(deg2rad(latA), deg2rad(lonA), 1.0015);
        glm::dvec3 pb = latLonToEcef(deg2rad(latB), deg2rad(lonB), 1.0015);
        out.push_back(glm::vec3(pa));
        out.push_back(glm::vec3(pb));
    }
}

void emitPolygon(const nlohmann::json& poly, std::vector<glm::vec3>& out) {
    if (!poly.is_array()) return;
    for (const auto& ring : poly) emitRing(ring, out);
}

}

Borders::~Borders() {
    if (vbo) glDeleteBuffers(1, &vbo);
    if (vao) glDeleteVertexArrays(1, &vao);
    if (prog) glDeleteProgram(prog);
}

bool Borders::init() {
    prog = loadShaderProgramFromMemory(furberus_shader_lines_vert,
                                       furberus_shader_lines_vert_size,
                                       furberus_shader_lines_frag,
                                       furberus_shader_lines_frag_size,
                                       "lines");
    if (!prog) return false;
    uMVPLoc = glGetUniformLocation(prog, "uMVP");
    uColorLoc = glGetUniformLocation(prog, "uColor");

    nlohmann::json root;
    try {
        root = nlohmann::json::parse(furberus_ne_geojson,
                                     furberus_ne_geojson + furberus_ne_geojson_size);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "GeoJSON parse error: %s\n", e.what());
        return false;
    }

    std::vector<glm::vec3> verts;
    if (root.contains("features") && root["features"].is_array()) {
        for (const auto& feat : root["features"]) {
            if (!feat.contains("geometry") || feat["geometry"].is_null()) continue;
            const auto& geom = feat["geometry"];
            std::string type = geom.value("type", "");
            const auto& coords = geom["coordinates"];
            if (type == "Polygon") {
                emitPolygon(coords, verts);
            } else if (type == "MultiPolygon") {
                if (!coords.is_array()) continue;
                for (const auto& poly : coords) emitPolygon(poly, verts);
            }
        }
    }
    vertexCount = static_cast<GLsizei>(verts.size());
    std::fprintf(stderr, "Borders: %d line vertices\n", (int)vertexCount);

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(glm::vec3), verts.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
    glBindVertexArray(0);

    return true;
}

void Borders::draw(const glm::mat4& view, const glm::mat4& proj, const glm::vec4& color) {
    if (!prog || !vao || vertexCount == 0) return;
    glm::mat4 mvp = proj * view;
    glUseProgram(prog);
    glUniformMatrix4fv(uMVPLoc, 1, GL_FALSE, &mvp[0][0]);
    glUniform4f(uColorLoc, color.r, color.g, color.b, color.a);
    glBindVertexArray(vao);
    glDrawArrays(GL_LINES, 0, vertexCount);
    glBindVertexArray(0);
}

}
