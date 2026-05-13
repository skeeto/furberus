#include "App.h"

#include "Embedded.h"
#include "GeoMath.h"
#include "Picking.h"
#include "Shader.h"
#include "Trajectory.h"
#include "Ui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl3.h>

namespace furberus {

App::~App() {
    if (linesProg) glDeleteProgram(linesProg);
    if (dynLineVbo) glDeleteBuffers(1, &dynLineVbo);
    if (dynLineVao) glDeleteVertexArrays(1, &dynLineVao);
    if (glctx) SDL_GL_DestroyContext(glctx);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
}

bool App::init() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    window = SDL_CreateWindow("Furberus", 1400, 900,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE |
                                  SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return false;
    }

    glctx = SDL_GL_CreateContext(window);
    if (!glctx) {
        std::fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        return false;
    }
    SDL_GL_MakeCurrent(window, glctx);
    SDL_GL_SetSwapInterval(1);

    if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(SDL_GL_GetProcAddress))) {
        std::fprintf(stderr, "gladLoadGL failed\n");
        return false;
    }
    std::fprintf(stderr, "GL: %s | %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));

    // ImGui.
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();
    if (!ImGui_ImplSDL3_InitForOpenGL(window, glctx)) {
        std::fprintf(stderr, "ImGui_ImplSDL3_InitForOpenGL failed\n");
        return false;
    }
    if (!ImGui_ImplOpenGL3_Init("#version 410 core")) {
        std::fprintf(stderr, "ImGui_ImplOpenGL3_Init failed\n");
        return false;
    }

    if (!globe.init()) {
        std::fprintf(stderr, "Globe init failed\n");
        return false;
    }
    if (!borders.init()) {
        std::fprintf(stderr, "Borders init failed\n");
        return false;
    }
    if (!units.init()) {
        std::fprintf(stderr, "Units init failed\n");
        return false;
    }

    linesProg = loadShaderProgramFromMemory(furberus_shader_lines_vert,
                                            furberus_shader_lines_vert_size,
                                            furberus_shader_lines_frag,
                                            furberus_shader_lines_frag_size,
                                            "lines");
    if (!linesProg) {
        std::fprintf(stderr, "lines shader failed\n");
        return false;
    }
    linesMvpLoc = glGetUniformLocation(linesProg, "uMVP");
    linesColorLoc = glGetUniformLocation(linesProg, "uColor");

    glGenVertexArrays(1, &dynLineVao);
    glBindVertexArray(dynLineVao);
    glGenBuffers(1, &dynLineVbo);
    glBindBuffer(GL_ARRAY_BUFFER, dynLineVbo);
    glBufferData(GL_ARRAY_BUFFER, 1024 * sizeof(glm::vec3), nullptr, GL_DYNAMIC_DRAW);
    dynLineVboCap = 1024;
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    return true;
}

int App::run() {
    while (running) {
        pollEvents();
        update();
        renderFrame();
        SDL_GL_SwapWindow(window);
    }
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    return 0;
}

void App::pollEvents() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        ImGui_ImplSDL3_ProcessEvent(&e);
        handleEvent(e);
    }
}

void App::handleEvent(const SDL_Event& e) {
    ImGuiIO& io = ImGui::GetIO();
    switch (e.type) {
        case SDL_EVENT_QUIT:
            running = false;
            break;
        case SDL_EVENT_KEY_DOWN:
            if (e.key.key == SDLK_ESCAPE) {
                if (mode != EditMode::None) {
                    mode = EditMode::None;
                    inProgress.clear();
                    setStatus("Edit cancelled.");
                }
            } else if (e.key.key == SDLK_RETURN && (mode == EditMode::AddLAVertex ||
                                                     mode == EditMode::AddDAVertex)) {
                // Close polygon on Enter.
                if (inProgress.size() >= 3) {
                    Polygon p;
                    p.name = newAreaNameBuf;
                    p.vertices = inProgress;
                    if (mode == EditMode::AddLAVertex) {
                        p.id = nextId("la", laCounter++);
                        p.color = {0.2f, 0.9f, 0.3f, 1.0f};
                        plan.lunchAreas.push_back(p);
                        setStatus("Lunch Area added: " + p.name);
                    } else {
                        p.id = nextId("da", daCounter++);
                        p.color = {0.9f, 0.3f, 0.2f, 1.0f};
                        plan.diningAreas.push_back(p);
                        setStatus("Dining Area added: " + p.name);
                    }
                    inProgress.clear();
                    mode = EditMode::None;
                }
            }
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (!io.WantCaptureMouse) {
                if (e.button.button == SDL_BUTTON_LEFT) {
                    onViewportClick(e.button.x, e.button.y);
                } else if (e.button.button == SDL_BUTTON_RIGHT) {
                    onViewportRightClick();
                }
            }
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if (!io.WantCaptureMouse && (e.motion.state & SDL_BUTTON_LMASK)) {
                // Drag camera only if we're not in a placement mode that consumes clicks.
                if (mode == EditMode::None) {
                    camera.drag(e.motion.xrel, e.motion.yrel);
                }
            }
            break;
        case SDL_EVENT_MOUSE_WHEEL:
            if (!io.WantCaptureMouse) {
                camera.zoom(e.wheel.y);
            }
            break;
        case SDL_EVENT_WINDOW_RESIZED:
            // Will be picked up next frame.
            break;
    }
}

void App::update() {
    SDL_GetWindowSize(window, &wPts, &hPts);
    SDL_GetWindowSizeInPixels(window, &wPx, &hPx);
    if (wPx <= 0 || hPx <= 0) return;

    // Update hover.
    hoverPoint.reset();
    hoverLatLon.reset();
    ImGuiIO& io = ImGui::GetIO();
    if (!io.WantCaptureMouse) {
        float mxPt, myPt;
        SDL_GetMouseState(&mxPt, &myPt);
        float scale = (wPts > 0) ? (float)wPx / (float)wPts : 1.0f;
        float mxPx = mxPt * scale;
        float myPx = myPt * scale;
        glm::ivec4 vp = globeViewport();
        // mouse y in pixel coords is from top-left in SDL; OpenGL viewport y is from bottom-left.
        // Picking math expects y-down screen coords relative to the viewport.
        if (mxPx >= vp.x && mxPx < vp.x + vp.z && myPx >= 0 && myPx < hPx) {
            float vpMx = mxPx - vp.x;
            float vpMy = myPx;  // already y-down in window pixels
            float aspect = (float)vp.z / (float)vp.w;
            auto ray = screenToWorldRay(vpMx, vpMy, vp.z, vp.w, camera.view(),
                                        camera.proj(aspect));
            auto hit = intersectRayUnitSphere(ray);
            if (hit) {
                hoverPoint = hit;
                auto [latR, lonR] = ecefToLatLon(*hit);
                hoverLatLon = LatLon{rad2deg(latR), rad2deg(lonR)};
            }
        }
    }
}

glm::ivec4 App::globeViewport() const {
    float scale = (wPts > 0) ? (float)wPx / (float)wPts : 1.0f;
    int xPx = (int)(panelWidthPts * scale);
    int wpx = std::max(1, wPx - xPx);
    return {xPx, 0, wpx, hPx};
}

void App::setStatus(std::string s) { statusMessage = std::move(s); }

LatLon App::polygonCentroid(const Polygon& p) const {
    if (p.vertices.empty()) return {};
    double slat = 0, slon = 0;
    for (auto& v : p.vertices) {
        slat += v.lat;
        slon += v.lon;
    }
    return {slat / p.vertices.size(), slon / p.vertices.size()};
}

const Polygon* App::findLa(const std::string& id) const {
    for (auto& p : plan.lunchAreas) if (p.id == id) return &p;
    return nullptr;
}
const Polygon* App::findDa(const std::string& id) const {
    for (auto& p : plan.diningAreas) if (p.id == id) return &p;
    return nullptr;
}

void App::onViewportClick(float mxPt, float myPt) {
    // Convert points → pixels.
    float scale = (wPts > 0) ? (float)wPx / (float)wPts : 1.0f;
    float mxPx = mxPt * scale;
    float myPx = myPt * scale;

    glm::ivec4 vp = globeViewport();
    if (mxPx < vp.x || mxPx >= vp.x + vp.z) return;

    float vpMx = mxPx - vp.x;
    float vpMy = myPx;
    float aspect = (float)vp.z / (float)vp.w;
    auto ray = screenToWorldRay(vpMx, vpMy, vp.z, vp.w, camera.view(),
                                camera.proj(aspect));
    auto hit = intersectRayUnitSphere(ray);
    if (!hit) return;
    auto [latR, lonR] = ecefToLatLon(*hit);
    LatLon ll{rad2deg(latR), rad2deg(lonR)};

    switch (mode) {
        case EditMode::AddLAVertex:
        case EditMode::AddDAVertex:
            inProgress.push_back(ll);
            setStatus("Vertex added (" + std::to_string(inProgress.size()) +
                      "). Right-click or Enter to close, Esc to cancel.");
            break;
        case EditMode::PlaceShip: {
            PointUnit u;
            u.id = nextId("ship", shipCounter++);
            u.name = newUnitNameBuf;
            u.lat = ll.lat;
            u.lon = ll.lon;
            plan.beagisShips.push_back(u);
            mode = EditMode::None;
            setStatus("Beagis Ship placed: " + u.name);
            break;
        }
        case EditMode::PlaceStation: {
            PointUnit u;
            u.id = nextId("stn", stationCounter++);
            u.name = newUnitNameBuf;
            u.lat = ll.lat;
            u.lon = ll.lon;
            plan.yippyTooStations.push_back(u);
            mode = EditMode::None;
            setStatus("Yippy-Too Station placed: " + u.name);
            break;
        }
        case EditMode::None:
        default:
            break;
    }
}

void App::onViewportRightClick() {
    if ((mode == EditMode::AddLAVertex || mode == EditMode::AddDAVertex) &&
        inProgress.size() >= 3) {
        Polygon p;
        p.name = newAreaNameBuf;
        p.vertices = inProgress;
        if (mode == EditMode::AddLAVertex) {
            p.id = nextId("la", laCounter++);
            p.color = {0.2f, 0.9f, 0.3f, 1.0f};
            plan.lunchAreas.push_back(p);
            setStatus("Lunch Area added: " + p.name);
        } else {
            p.id = nextId("da", daCounter++);
            p.color = {0.9f, 0.3f, 0.2f, 1.0f};
            plan.diningAreas.push_back(p);
            setStatus("Dining Area added: " + p.name);
        }
        inProgress.clear();
        mode = EditMode::None;
    }
}

void App::drawLineList(const std::vector<glm::vec3>& segs, const glm::vec4& color,
                       const glm::mat4& view, const glm::mat4& proj) {
    if (segs.empty()) return;
    glm::mat4 mvp = proj * view;

    glBindBuffer(GL_ARRAY_BUFFER, dynLineVbo);
    if ((GLsizei)segs.size() > dynLineVboCap) {
        dynLineVboCap = (GLsizei)segs.size() * 2;
        glBufferData(GL_ARRAY_BUFFER, dynLineVboCap * sizeof(glm::vec3), nullptr, GL_DYNAMIC_DRAW);
    }
    glBufferSubData(GL_ARRAY_BUFFER, 0, segs.size() * sizeof(glm::vec3), segs.data());

    glUseProgram(linesProg);
    glUniformMatrix4fv(linesMvpLoc, 1, GL_FALSE, &mvp[0][0]);
    glUniform4f(linesColorLoc, color.r, color.g, color.b, color.a);
    glBindVertexArray(dynLineVao);
    glDrawArrays(GL_LINES, 0, (GLsizei)segs.size());
    glBindVertexArray(0);
}

static std::vector<glm::vec3> arcSegmentsForPolygon(const std::vector<LatLon>& verts,
                                                    double radius, bool closed) {
    std::vector<glm::vec3> out;
    if (verts.size() < 2) return out;
    auto ll2vec = [radius](const LatLon& ll) {
        return latLonToEcef(deg2rad(ll.lat), deg2rad(ll.lon), radius);
    };
    int N = (int)verts.size();
    int edges = closed ? N : N - 1;
    for (int i = 0; i < edges; ++i) {
        const LatLon& a = verts[i];
        const LatLon& b = verts[(i + 1) % N];
        auto arc = greatCircleArc(ll2vec(a), ll2vec(b), 32, radius);
        for (size_t k = 0; k + 1 < arc.size(); ++k) {
            out.push_back(arc[k]);
            out.push_back(arc[k + 1]);
        }
    }
    return out;
}

void App::drawPolygon(const Polygon& p, const glm::vec4& color,
                      const glm::mat4& view, const glm::mat4& proj) {
    auto segs = arcSegmentsForPolygon(p.vertices, 1.002, true);
    drawLineList(segs, color, view, proj);
}

void App::drawInProgress(const glm::mat4& view, const glm::mat4& proj) {
    if (inProgress.empty()) return;
    auto segs = arcSegmentsForPolygon(inProgress, 1.003, false);
    drawLineList(segs, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f), view, proj);
    // Also draw small markers at each vertex.
    std::vector<glm::vec3> dots;
    for (auto& v : inProgress) {
        glm::dvec3 p = latLonToEcef(deg2rad(v.lat), deg2rad(v.lon), 1.005);
        glm::vec3 c(p);
        // Tiny cross via two short line pairs.
        dots.push_back(c + glm::vec3(0.005f, 0, 0));
        dots.push_back(c - glm::vec3(0.005f, 0, 0));
        dots.push_back(c + glm::vec3(0, 0.005f, 0));
        dots.push_back(c - glm::vec3(0, 0.005f, 0));
    }
    drawLineList(dots, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f), view, proj);
}

void App::drawTreats(const glm::mat4& view, const glm::mat4& proj) {
    for (auto& t : plan.treats) {
        auto path = integrateTrajectory(deg2rad(t.launch.lat), deg2rad(t.launch.lon),
                                        deg2rad(t.target.lat), deg2rad(t.target.lon),
                                        t.flightTimeSec);
        if (path.size() < 2) continue;
        std::vector<glm::vec3> segs;
        segs.reserve((path.size() - 1) * 2);
        for (size_t i = 0; i + 1 < path.size(); ++i) {
            segs.push_back(path[i]);
            segs.push_back(path[i + 1]);
        }
        glm::vec4 c(t.color[0], t.color[1], t.color[2], t.color[3]);
        drawLineList(segs, c, view, proj);
    }
}

void App::drawUnits(const glm::mat4& view, const glm::mat4& proj) {
    for (auto& s : plan.beagisShips) {
        auto m = UnitMeshes::surfaceFrame(deg2rad(s.lat), deg2rad(s.lon), 0.0f);
        units.drawCone(view, proj, m, glm::vec4(1.0f, 0.55f, 0.1f, 1.0f), sunDir);
    }
    for (auto& s : plan.yippyTooStations) {
        auto m = UnitMeshes::surfaceFrame(deg2rad(s.lat), deg2rad(s.lon), 0.007f);
        units.drawCube(view, proj, m, glm::vec4(0.2f, 0.8f, 0.95f, 1.0f), sunDir);
    }
}

void App::drawUnitLabels() {
    auto vp = globeViewport();
    float aspect = (float)vp.z / (float)vp.w;
    glm::mat4 V = camera.view();
    glm::mat4 P = camera.proj(aspect);
    glm::mat4 VP = P * V;
    glm::vec3 eye = camera.eye();

    auto project = [&](const glm::vec3& worldPos) -> std::optional<ImVec2> {
        glm::vec4 clip = VP * glm::vec4(worldPos, 1.0f);
        if (clip.w <= 0) return std::nullopt;
        glm::vec3 ndc = glm::vec3(clip) / clip.w;
        if (std::abs(ndc.x) > 1.1f || std::abs(ndc.y) > 1.1f) return std::nullopt;
        // Convert NDC (within viewport) to window-point coordinates.
        float xPt = panelWidthPts + ((ndc.x * 0.5f + 0.5f) * (wPts - panelWidthPts));
        float yPt = (1.0f - (ndc.y * 0.5f + 0.5f)) * hPts;
        return ImVec2(xPt, yPt);
    };

    auto behindGlobe = [&](const glm::vec3& worldPos) {
        glm::vec3 toEye = eye - worldPos;
        // If the projection of worldPos onto the eye-direction puts it past the globe, it's occluded.
        // Cheap: if angle between eye-direction and surface-normal at worldPos > 90°, occluded.
        glm::vec3 n = glm::normalize(worldPos);
        glm::vec3 d = glm::normalize(toEye);
        return glm::dot(n, d) < 0.0f;
    };

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    auto labelPoint = [&](const std::string& name, double lat, double lon, ImU32 col) {
        glm::dvec3 p = latLonToEcef(deg2rad(lat), deg2rad(lon), 1.0);
        glm::vec3 anchor(p);
        glm::vec3 labelWorld = anchor * 1.04f;
        if (behindGlobe(anchor)) return;
        auto sp = project(labelWorld);
        if (!sp) return;
        dl->AddText(ImVec2(sp->x + 6, sp->y - 8), col, name.c_str());
    };

    for (auto& s : plan.beagisShips) labelPoint(s.name, s.lat, s.lon, IM_COL32(255, 180, 60, 255));
    for (auto& s : plan.yippyTooStations) labelPoint(s.name, s.lat, s.lon, IM_COL32(80, 220, 250, 255));
    for (auto& a : plan.lunchAreas) {
        auto c = polygonCentroid(a);
        labelPoint(a.name, c.lat, c.lon, IM_COL32(120, 240, 130, 255));
    }
    for (auto& a : plan.diningAreas) {
        auto c = polygonCentroid(a);
        labelPoint(a.name, c.lat, c.lon, IM_COL32(240, 130, 110, 255));
    }
}

void App::renderFrame() {
    if (wPx <= 0 || hPx <= 0) return;

    // ImGui new frame first (so UI panel and frame work the same).
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    renderUi();

    // Render the 3D scene into the globe viewport.
    glViewport(0, 0, wPx, hPx);
    glClearColor(0.04f, 0.05f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    auto vp = globeViewport();
    glViewport(vp.x, vp.y, vp.z, vp.w);
    glEnable(GL_SCISSOR_TEST);
    glScissor(vp.x, vp.y, vp.z, vp.w);

    float aspect = (float)vp.z / (float)vp.w;
    glm::mat4 V = camera.view();
    glm::mat4 P = camera.proj(aspect);

    globe.draw(V, P, sunDir);
    borders.draw(V, P, glm::vec4(0.95f, 0.85f, 0.2f, 1.0f));

    for (auto& a : plan.lunchAreas) {
        drawPolygon(a, glm::vec4(a.color[0], a.color[1], a.color[2], a.color[3]), V, P);
    }
    for (auto& a : plan.diningAreas) {
        drawPolygon(a, glm::vec4(a.color[0], a.color[1], a.color[2], a.color[3]), V, P);
    }
    drawInProgress(V, P);
    drawTreats(V, P);

    drawUnits(V, P);

    glDisable(GL_SCISSOR_TEST);

    // Labels (after 3D, drawn over).
    drawUnitLabels();

    // Hover marker + lat/lon overlay.
    if (hoverLatLon) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "lat %7.2f  lon %7.2f", hoverLatLon->lat, hoverLatLon->lon);
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        dl->AddText(ImVec2(panelWidthPts + 8, hPts - 24),
                    IM_COL32(220, 220, 220, 255), buf);
    }

    // ImGui flush (renders on top).
    glViewport(0, 0, wPx, hPx);
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void App::renderUi() {
    drawUi(*this);
}

}
