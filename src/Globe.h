#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>

namespace furberus {

class Globe {
public:
    Globe() = default;
    ~Globe();

    Globe(const Globe&) = delete;
    Globe& operator=(const Globe&) = delete;

    bool init();
    void draw(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& sunDir);

private:
    GLuint vao = 0, vbo = 0, ibo = 0;
    GLuint tex = 0;
    GLuint prog = 0;
    GLsizei indexCount = 0;

    GLint uMVPLoc = -1;
    GLint uEarthLoc = -1;
    GLint uSunDirLoc = -1;
};

}
