#pragma once

#include <glad/gl.h>
#include <cstddef>

namespace furberus {

GLuint loadShaderProgramFromMemory(const char* vertSrc, std::size_t vertLen,
                                   const char* fragSrc, std::size_t fragLen,
                                   const char* tag);

}
