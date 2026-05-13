#include "Ui.h"

#include "App.h"
#include "Plan.h"

#include <algorithm>
#include <cstdio>
#include <imgui.h>
#include <string>

namespace furberus {

static const char* modeLabel(EditMode m) {
    switch (m) {
        case EditMode::None: return "Idle";
        case EditMode::AddLAVertex: return "Adding Lunch Area vertices";
        case EditMode::AddDAVertex: return "Adding Dining Area vertices";
        case EditMode::PlaceShip: return "Placing Beagis Ship";
        case EditMode::PlaceStation: return "Placing Yippy-Too Station";
    }
    return "?";
}

static void drawPolygonList(App& app, std::vector<Polygon>& list,
                            const char* kind, EditMode addMode,
                            std::string& selectedId) {
    ImGui::TextWrapped("%s - trace by clicking points on the globe.", kind);
    ImGui::InputText("Name", app.newAreaNameBuf, sizeof(app.newAreaNameBuf));
    if (app.mode == addMode) {
        ImGui::TextColored(ImVec4(1, 1, 0.4f, 1), "Click on globe to add vertex (%zu so far)",
                           app.inProgress.size());
        if (ImGui::Button("Close polygon (Enter)") && app.inProgress.size() >= 3) {
            Polygon p;
            p.name = app.newAreaNameBuf;
            p.vertices = app.inProgress;
            p.id = nextId(addMode == EditMode::AddLAVertex ? "la" : "da",
                          addMode == EditMode::AddLAVertex ? app.laCounter++ : app.daCounter++);
            p.color = (addMode == EditMode::AddLAVertex)
                          ? std::array<float, 4>{0.2f, 0.9f, 0.3f, 1.0f}
                          : std::array<float, 4>{0.9f, 0.3f, 0.2f, 1.0f};
            list.push_back(p);
            app.inProgress.clear();
            app.mode = EditMode::None;
            app.setStatus(std::string(kind) + " added: " + p.name);
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel (Esc)")) {
            app.inProgress.clear();
            app.mode = EditMode::None;
        }
    } else {
        if (ImGui::Button("Add new")) {
            app.inProgress.clear();
            app.mode = addMode;
            app.setStatus("Click on globe to add vertices. Right-click or Enter to close.");
        }
    }

    ImGui::Separator();
    ImGui::Text("Existing (%zu):", list.size());
    if (ImGui::BeginListBox("##list", ImVec2(-FLT_MIN, 140))) {
        for (auto& p : list) {
            bool sel = (p.id == selectedId);
            std::string label = p.name + " (" + p.id + ", " +
                                std::to_string(p.vertices.size()) + " pts)##" + p.id;
            if (ImGui::Selectable(label.c_str(), sel)) selectedId = p.id;
        }
        ImGui::EndListBox();
    }
    if (!selectedId.empty()) {
        auto it = std::find_if(list.begin(), list.end(),
                               [&](const Polygon& p) { return p.id == selectedId; });
        if (it != list.end()) {
            ImGui::Text("Selected: %s", it->name.c_str());
            ImGui::ColorEdit4("Color", it->color.data());
            if (ImGui::Button("Delete")) {
                list.erase(it);
                selectedId.clear();
            }
        }
    }
}

static void drawPointUnitList(App& app, std::vector<PointUnit>& list,
                              const char* kind, EditMode placeMode,
                              std::string& selectedId, int& counter,
                              const char* idPrefix) {
    ImGui::TextWrapped("%s - click 'Place new' then click the globe.", kind);
    ImGui::InputText("Name", app.newUnitNameBuf, sizeof(app.newUnitNameBuf));
    if (app.mode == placeMode) {
        ImGui::TextColored(ImVec4(1, 1, 0.4f, 1), "Click on globe to place.");
        if (ImGui::Button("Cancel")) app.mode = EditMode::None;
    } else {
        if (ImGui::Button("Place new")) {
            app.mode = placeMode;
            app.setStatus(std::string("Click on globe to place ") + kind);
        }
    }
    (void)counter;
    (void)idPrefix;
    ImGui::Separator();
    ImGui::Text("Existing (%zu):", list.size());
    if (ImGui::BeginListBox("##list", ImVec2(-FLT_MIN, 140))) {
        for (auto& u : list) {
            bool sel = (u.id == selectedId);
            char buf[256];
            std::snprintf(buf, sizeof(buf), "%s (%.2f, %.2f)##%s",
                          u.name.c_str(), u.lat, u.lon, u.id.c_str());
            if (ImGui::Selectable(buf, sel)) selectedId = u.id;
        }
        ImGui::EndListBox();
    }
    if (!selectedId.empty()) {
        auto it = std::find_if(list.begin(), list.end(),
                               [&](const PointUnit& u) { return u.id == selectedId; });
        if (it != list.end()) {
            ImGui::Text("Selected: %s", it->name.c_str());
            ImGui::InputScalar("lat", ImGuiDataType_Double, &it->lat, nullptr, nullptr, "%.4f");
            ImGui::InputScalar("lon", ImGuiDataType_Double, &it->lon, nullptr, nullptr, "%.4f");
            it->lat = std::clamp(it->lat, -90.0, 90.0);
            it->lon = std::clamp(it->lon, -180.0, 180.0);
            if (ImGui::Button("Delete")) {
                list.erase(it);
                selectedId.clear();
            }
        }
    }
}

static void drawTreatTab(App& app) {
    ImGui::TextWrapped("Treats fly from a Lunch Area centroid to a Dining Area centroid.");
    ImGui::InputText("Name", app.newTreatNameBuf, sizeof(app.newTreatNameBuf));

    // LA picker.
    const char* curLaName = "(none)";
    if (auto* la = app.findLa(app.newTreatFromLaId)) curLaName = la->name.c_str();
    if (ImGui::BeginCombo("From LA", curLaName)) {
        for (auto& la : app.plan.lunchAreas) {
            bool sel = (la.id == app.newTreatFromLaId);
            std::string lbl = la.name + "##" + la.id;
            if (ImGui::Selectable(lbl.c_str(), sel)) app.newTreatFromLaId = la.id;
        }
        ImGui::EndCombo();
    }

    // DA picker.
    const char* curDaName = "(none)";
    if (auto* da = app.findDa(app.newTreatToDaId)) curDaName = da->name.c_str();
    if (ImGui::BeginCombo("To DA", curDaName)) {
        for (auto& da : app.plan.diningAreas) {
            bool sel = (da.id == app.newTreatToDaId);
            std::string lbl = da.name + "##" + da.id;
            if (ImGui::Selectable(lbl.c_str(), sel)) app.newTreatToDaId = da.id;
        }
        ImGui::EndCombo();
    }
    ImGui::InputDouble("Flight time (s)", &app.newTreatFlightSec, 30.0, 120.0, "%.0f");
    app.newTreatFlightSec = std::clamp(app.newTreatFlightSec, 60.0, 7200.0);
    ImGui::SliderInt("Count per click", &app.newTreatCount, 1, 64);

    bool can = !app.plan.lunchAreas.empty() && !app.plan.diningAreas.empty();
    if (ImGui::Button("Add Treat") && can) {
        std::string laId = app.newTreatFromLaId.empty() ? app.plan.lunchAreas.front().id
                                                        : app.newTreatFromLaId;
        std::string daId = app.newTreatToDaId.empty() ? app.plan.diningAreas.front().id
                                                      : app.newTreatToDaId;
        const Polygon* la = app.findLa(laId);
        const Polygon* da = app.findDa(daId);
        if (la && da && !la->vertices.empty() && !da->vertices.empty()) {
            for (int i = 0; i < app.newTreatCount; ++i) {
                Treat t;
                t.id = nextId("treat", app.treatCounter++);
                t.name = app.newTreatNameBuf;
                t.fromLaId = la->id;
                t.toDaId = da->id;
                t.launch = randomPointInPolygon(*la, app.rng);
                t.target = randomPointInPolygon(*da, app.rng);
                t.flightTimeSec = app.newTreatFlightSec;
                t.color = {1.0f, 0.2f, 0.9f, 1.0f};
                app.plan.treats.push_back(t);
            }
            app.setStatus("Added " + std::to_string(app.newTreatCount) + " treat(s).");
        }
    }

    ImGui::Separator();
    ImGui::Text("Treats (%zu):", app.plan.treats.size());
    if (ImGui::BeginListBox("##treats", ImVec2(-FLT_MIN, 140))) {
        for (auto& t : app.plan.treats) {
            bool sel = (t.id == app.selectedTreatId);
            std::string label = t.name + " : " + t.fromLaId + " -> " + t.toDaId + "##" + t.id;
            if (ImGui::Selectable(label.c_str(), sel)) app.selectedTreatId = t.id;
        }
        ImGui::EndListBox();
    }
    if (!app.selectedTreatId.empty()) {
        auto it = std::find_if(app.plan.treats.begin(), app.plan.treats.end(),
                               [&](const Treat& t) { return t.id == app.selectedTreatId; });
        if (it != app.plan.treats.end()) {
            ImGui::InputScalar("Flight time", ImGuiDataType_Double, &it->flightTimeSec,
                               nullptr, nullptr, "%.0f s");
            it->flightTimeSec = std::clamp(it->flightTimeSec, 60.0, 7200.0);
            ImGui::ColorEdit4("Color", it->color.data());
            if (ImGui::Button("Delete")) {
                app.plan.treats.erase(it);
                app.selectedTreatId.clear();
            }
        }
    }
}

void drawUi(App& app) {
    // File menu.
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("New")) {
                app.plan = PlanData{};
                app.laCounter = app.daCounter = app.treatCounter = 1;
                app.shipCounter = app.stationCounter = 1;
                app.selectedLaId.clear();
                app.selectedDaId.clear();
                app.selectedTreatId.clear();
                app.selectedShipId.clear();
                app.selectedStationId.clear();
                app.setStatus("New plan.");
            }
            if (ImGui::MenuItem("Quit")) app.running = false;
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }

    float menuH = ImGui::GetFrameHeight();
    ImGui::SetNextWindowPos(ImVec2(0, menuH), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(app.panelWidthPts, app.hPts - menuH), ImGuiCond_Always);
    ImGui::Begin("Plan", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);

    ImGui::Text("Furberus PoC");
    ImGui::TextDisabled("%s", modeLabel(app.mode));
    ImGui::Separator();

    // File operations.
    ImGui::InputText("File", app.saveFileNameBuf, sizeof(app.saveFileNameBuf));
    if (ImGui::Button("Save")) {
        std::string err;
        if (savePlan(app.plan, app.saveFileNameBuf, &err)) {
            app.setStatus(std::string("Saved to ") + app.saveFileNameBuf);
        } else {
            app.setStatus("Save failed: " + err);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Load")) {
        std::string err;
        PlanData tmp;
        if (loadPlan(tmp, app.saveFileNameBuf, &err)) {
            app.plan = std::move(tmp);
            app.selectedLaId.clear();
            app.selectedDaId.clear();
            app.selectedTreatId.clear();
            app.selectedShipId.clear();
            app.selectedStationId.clear();
            app.setStatus(std::string("Loaded ") + app.saveFileNameBuf);
        } else {
            app.setStatus("Load failed: " + err);
        }
    }

    ImGui::Separator();

    if (ImGui::BeginTabBar("MainTabs")) {
        if (ImGui::BeginTabItem("Lunch Areas")) {
            drawPolygonList(app, app.plan.lunchAreas, "Lunch Areas",
                            EditMode::AddLAVertex, app.selectedLaId);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Dining Areas")) {
            drawPolygonList(app, app.plan.diningAreas, "Dining Areas",
                            EditMode::AddDAVertex, app.selectedDaId);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Treats")) {
            drawTreatTab(app);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Ships")) {
            drawPointUnitList(app, app.plan.beagisShips, "Beagis Ships",
                              EditMode::PlaceShip, app.selectedShipId,
                              app.shipCounter, "ship");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Stations")) {
            drawPointUnitList(app, app.plan.yippyTooStations, "Yippy-Too Stations",
                              EditMode::PlaceStation, app.selectedStationId,
                              app.stationCounter, "stn");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("View")) {
            ImGui::SliderFloat3("Sun dir", &app.sunDir.x, -1.0f, 1.0f);
            ImGui::SliderFloat("Cam yaw", &app.camera.yaw, -3.14f, 3.14f);
            ImGui::SliderFloat("Cam pitch", &app.camera.pitch, -1.5f, 1.5f);
            ImGui::SliderFloat("Cam dist", &app.camera.distance, 1.05f, 20.0f);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::Separator();
    ImGui::TextWrapped("%s", app.statusMessage.c_str());

    ImGui::End();
}

}
