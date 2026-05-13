cmake_minimum_required(VERSION 3.24)
project(furberus C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 23)  # for #embed in Embedded.c
set(CMAKE_C_STANDARD_REQUIRED ON)

if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES arm64)
endif()

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

# --- SDL3 ---------------------------------------------------------------------
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
# SDL3's CMake tries to read git revision from the surrounding repo when its
# own source has no .git (which is our case — we ship a tarball). Set the
# revision explicitly so it doesn't dig into our parent .git/packed-refs.
set(SDL_REVISION "SDL3-release-3.2.10" CACHE STRING "" FORCE)
FetchContent_Declare(
    SDL3
    URL "https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.2.10.tar.gz"
    URL_HASH SHA256=8a6ddc3e70de897f7921da275ac71e375de89dad802aa2932649d1fea9068478
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
)

# glad v2 (OpenGL 4.1 Core loader): pre-generated sources are checked in at
# third_party/glad/, see add_library(furberus_glad ...) below.

# --- GLM ----------------------------------------------------------------------
FetchContent_Declare(
    glm
    URL "https://github.com/g-truc/glm/archive/refs/tags/1.0.1.tar.gz"
    URL_HASH SHA256=9f3174561fd26904b23f0db5e560971cbf9b3cbda0b280f04d5c379d03bf234c
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
)

# --- nlohmann_json ------------------------------------------------------------
set(JSON_BuildTests OFF CACHE INTERNAL "")
set(JSON_Install OFF CACHE INTERNAL "")
FetchContent_Declare(
    nlohmann_json
    URL "https://github.com/nlohmann/json/archive/refs/tags/v3.11.3.tar.gz"
    URL_HASH SHA256=0d8ef5af7f9794e3263480193c491549b2ba6cc74bb018906202ada498a79406
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
)

# --- Dear ImGui (no CMakeLists; we compile its sources directly) -------------
FetchContent_Declare(
    imgui
    URL "https://github.com/ocornut/imgui/archive/refs/tags/v1.91.5.tar.gz"
    URL_HASH SHA256=2aa2d169c569368439e5d5667e0796d09ca5cc6432965ce082e516937d7db254
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
)

# --- stb (single-header image loader, pinned commit) -------------------------
FetchContent_Declare(
    stb
    URL "https://github.com/nothings/stb/archive/31c1ad37456438565541f4919958214b6e762fb4.tar.gz"
    URL_HASH SHA256=e4e3bba9c572a4a4148373a914d88ea0f0d11de8cc2c66739926e7eca0223319
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
)

FetchContent_MakeAvailable(SDL3 glm nlohmann_json imgui stb)

# glad: pre-generated for OpenGL 4.1 Core, checked into the repo.
add_library(furberus_glad STATIC third_party/glad/src/gl.c)
target_include_directories(furberus_glad PUBLIC third_party/glad/include)

# ImGui as a static lib of its sources + the SDL3/OpenGL3 backends.
add_library(furberus_imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(furberus_imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(furberus_imgui PUBLIC SDL3::SDL3-static)

# stb as a header-only interface lib.
add_library(furberus_stb INTERFACE)
target_include_directories(furberus_stb INTERFACE ${stb_SOURCE_DIR})

# --- Asset download (Blue Marble) at configure time --------------------------
set(BLUE_MARBLE_URL "https://eoimages.gsfc.nasa.gov/images/imagerecords/73000/73751/world.topo.bathy.200407.3x5400x2700.jpg")
set(BLUE_MARBLE_OUT "${CMAKE_CURRENT_SOURCE_DIR}/assets/earth.jpg")
if(NOT EXISTS "${BLUE_MARBLE_OUT}")
    message(STATUS "Downloading Blue Marble texture (~2.2 MB)...")
    file(DOWNLOAD "${BLUE_MARBLE_URL}" "${BLUE_MARBLE_OUT}"
        SHOW_PROGRESS
        TIMEOUT 60
        STATUS dl_status
    )
    list(GET dl_status 0 dl_code)
    list(GET dl_status 1 dl_msg)
    if(NOT dl_code EQUAL 0)
        file(REMOVE "${BLUE_MARBLE_OUT}")
        message(WARNING "Blue Marble download failed: ${dl_msg}\nPlace a JPG manually at: ${BLUE_MARBLE_OUT}")
    endif()
endif()

# --- Embedded assets ----------------------------------------------------------
# Generate src/Embedded.c from the .in template with absolute asset paths baked
# in. This avoids needing per-compiler #embed search-path flags (Clang wants
# --embed-dir=, GCC uses -I, etc.).
set(FURBERUS_ASSET_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Embedded.c.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/Embedded.c"
    @ONLY
)

# --- The app ------------------------------------------------------------------
add_executable(furberus WIN32 MACOSX_BUNDLE
    src/main.cpp
    src/App.cpp
    src/Camera.cpp
    src/Globe.cpp
    src/Borders.cpp
    src/Picking.cpp
    src/Plan.cpp
    src/Trajectory.cpp
    src/Units.cpp
    src/Shader.cpp
    src/GeoMath.cpp
    src/Ui.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/generated/Embedded.c"
)
target_include_directories(furberus PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")

set_target_properties(furberus PROPERTIES
    OUTPUT_NAME "Furberus"
    MACOSX_BUNDLE_BUNDLE_NAME "Furberus"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.furberus.app"
    MACOSX_BUNDLE_BUNDLE_VERSION "0.1"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "0.1"
    MACOSX_BUNDLE_INFO_STRING "Furberus PoC"
)

target_link_libraries(furberus PRIVATE
    SDL3::SDL3-static
    furberus_glad
    glm::glm
    nlohmann_json::nlohmann_json
    furberus_imgui
    furberus_stb
)

target_compile_options(furberus PRIVATE
    -Wall -Wextra -Wno-deprecated-declarations
)

if(APPLE)
    target_link_libraries(furberus PRIVATE
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
endif()

# All assets are baked into the binary via #embed in src/Embedded.c; nothing
# needs to be copied at build time.
