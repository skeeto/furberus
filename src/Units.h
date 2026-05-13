#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>

namespace furberus {

class UnitMeshes {
public:
    UnitMeshes() = default;
    ~UnitMeshes();

    UnitMeshes(const UnitMeshes&) = delete;
    UnitMeshes& operator=(const UnitMeshes&) = delete;

    bool init();

    void drawCone(const glm::mat4& view, const glm::mat4& proj, const glm::mat4& model,
                  const glm::vec4& color, const glm::vec3& sunDir);
    void drawCube(const glm::mat4& view, const glm::mat4& proj, const glm::mat4& model,
                  const glm::vec4& color, const glm::vec3& sunDir);

    static glm::mat4 surfaceFrame(double latRad, double lonRad, float surfaceLift);

private:
    void drawMesh(GLuint vao, GLsizei count, const glm::mat4& view, const glm::mat4& proj,
                  const glm::mat4& model, const glm::vec4& color, const glm::vec3& sunDir);

    GLuint coneVao = 0, coneVbo = 0, coneIbo = 0;
    GLsizei coneCount = 0;
    GLuint cubeVao = 0, cubeVbo = 0, cubeIbo = 0;
    GLsizei cubeCount = 0;

    GLuint prog = 0;
    GLint uMVPLoc = -1, uModelLoc = -1, uColorLoc = -1, uSunDirLoc = -1;
};

}
