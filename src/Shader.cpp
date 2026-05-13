#include "Shader.h"

#include <cstdio>
#include <vector>

namespace furberus {

static GLuint compile(GLenum kind, const char* src, GLint len, const char* tag) {
    GLuint sh = glCreateShader(kind);
    glShaderSource(sh, 1, &src, &len);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint logLen = 0;
        glGetShaderiv(sh, GL_INFO_LOG_LENGTH, &logLen);
        std::vector<char> log(logLen > 1 ? logLen : 1);
        glGetShaderInfoLog(sh, logLen, nullptr, log.data());
        std::fprintf(stderr, "Shader compile failed (%s): %s\n", tag, log.data());
        glDeleteShader(sh);
        return 0;
    }
    return sh;
}

GLuint loadShaderProgramFromMemory(const char* vertSrc, std::size_t vertLen,
                                   const char* fragSrc, std::size_t fragLen,
                                   const char* tag) {
    GLuint vs = compile(GL_VERTEX_SHADER, vertSrc, static_cast<GLint>(vertLen), tag);
    GLuint fs = compile(GL_FRAGMENT_SHADER, fragSrc, static_cast<GLint>(fragLen), tag);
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

    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint logLen = 0;
        glGetProgramiv(prog, GL_INFO_LOG_LENGTH, &logLen);
        std::vector<char> log(logLen > 1 ? logLen : 1);
        glGetProgramInfoLog(prog, logLen, nullptr, log.data());
        std::fprintf(stderr, "Program link failed (%s): %s\n", tag, log.data());
        glDeleteProgram(prog);
        return 0;
    }
    return prog;
}

}
