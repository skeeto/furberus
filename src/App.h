#pragma once

#include <SDL3/SDL.h>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "Borders.h"
#include "Camera.h"
#include "Globe.h"
#include "Plan.h"
#include "Units.h"

namespace furberus {

enum class EditMode {
    None,
    AddLAVertex,
    AddDAVertex,
    PlaceShip,
    PlaceStation,
};

class App {
public:
    bool init();
    int run();
    ~App();

    // SDL/GL state.
    SDL_Window* window = nullptr;
    SDL_GLContext glctx = nullptr;
    int wPx = 0, hPx = 0;
    int wPts = 0, hPts = 0;
    float panelWidthPts = 360.0f;
    bool running = true;

    // Scene.
    Camera camera;
    Globe globe;
    Borders borders;
    UnitMeshes units;
    glm::vec3 sunDir{1.0f, 0.5f, 0.5f};

    // Plan state.
    PlanData plan;
    EditMode mode = EditMode::None;
    std::vector<LatLon> inProgress;
    int laCounter = 1, daCounter = 1, treatCounter = 1, shipCounter = 1, stationCounter = 1;

    // UI ephemeral state.
    char saveFileNameBuf[256] = "plan.furberus.json";
    char newAreaNameBuf[128] = "Area";
    char newUnitNameBuf[128] = "Unit";
    char newTreatNameBuf[128] = "Bacon Bit";
    std::string statusMessage;
    std::string newTreatFromLaId;
    std::string newTreatToDaId;
    double newTreatFlightSec = 600.0;
    int newTreatCount = 8;
    std::mt19937 rng{std::random_device{}()};

    // Selection.
    std::string selectedLaId;
    std::string selectedDaId;
    std::string selectedTreatId;
    std::string selectedShipId;
    std::string selectedStationId;

    // Hover state (set each frame).
    std::optional<glm::vec3> hoverPoint;
    std::optional<LatLon> hoverLatLon;

    // Dynamic line drawing.
    GLuint linesProg = 0;
    GLint linesMvpLoc = -1, linesColorLoc = -1;
    GLuint dynLineVao = 0, dynLineVbo = 0;
    GLsizei dynLineVboCap = 0;

    // Helpers.
    void pollEvents();
    void handleEvent(const SDL_Event& e);
    void update();
    void renderFrame();
    void renderUi();
    void onViewportClick(float mxPx, float myPx);
    void onViewportRightClick();
    void drawLineList(const std::vector<glm::vec3>& segments, const glm::vec4& color,
                      const glm::mat4& view, const glm::mat4& proj);
    void drawPolygon(const Polygon& p, const glm::vec4& color,
                     const glm::mat4& view, const glm::mat4& proj);
    void drawInProgress(const glm::mat4& view, const glm::mat4& proj);
    void drawTreats(const glm::mat4& view, const glm::mat4& proj);
    void drawUnits(const glm::mat4& view, const glm::mat4& proj);
    void drawUnitLabels();
    glm::ivec4 globeViewport() const;
    void setStatus(std::string s);
    LatLon polygonCentroid(const Polygon& p) const;
    const Polygon* findLa(const std::string& id) const;
    const Polygon* findDa(const std::string& id) const;
};

}
