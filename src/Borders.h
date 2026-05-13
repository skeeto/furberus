#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>

namespace furberus {

class Borders {
public:
    Borders() = default;
    ~Borders();

    Borders(const Borders&) = delete;
    Borders& operator=(const Borders&) = delete;

    bool init();
    void draw(const glm::mat4& view, const glm::mat4& proj, const glm::vec4& color);

private:
    GLuint vao = 0, vbo = 0;
    GLuint prog = 0;
    GLsizei vertexCount = 0;

    GLint uMVPLoc = -1;
    GLint uColorLoc = -1;
};

}
