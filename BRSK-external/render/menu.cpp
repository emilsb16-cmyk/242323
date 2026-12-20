// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

// ROB RUN // basic imgui menu (aimbot + esp only)
#include "overlay.hpp"
#include "../features/esp.hpp"
#include "imgui.h"

#include <cstdio>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <string>
#include <vector>

// DebugState is defined in main.cpp (this file is #include'd there).
extern DebugState dbg;

static const char* bone_label(int b) {
    static const char* names[] = { "Head", "Neck", "Chest", "Pelvis" };
    return (b >= 0 && b < 4) ? names[b] : "-";
}

static const char* akey_label(int k) {
    static const char* names[] = { "Right Mouse", "Mouse 5", "Mouse 4", "Left Mouse" };
    return (k >= 0 && k < 4) ? names[k] : "-";
}

// ---------------------------------------------------------------------------
// Entry point: basic ImGui window, two tabs (Aimbot, Visuals)
// ---------------------------------------------------------------------------
inline void render_menu(bool& open, EspConfig& esp, AimbotConfig& aim, bool& unload_requested) {
    if (!open) return;

    ImGui::SetNextWindowSize(ImVec2(520.f, 460.f), ImGuiCond_FirstUseEver);
    ImGui::Begin("BRSK", &open,
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar);

    if (ImGui::BeginTabBar("##tabs", ImGuiTabBarFlags_NoTooltip)) {
        if (ImGui::BeginTabItem("Aimbot")) {
            ImGui::Checkbox("Enable Aimbot", &aim.enabled);

            static const char* akeys[] = { "Right Mouse", "Mouse 5", "Mouse 4", "Left Mouse" };
            ImGui::Combo("Aim Key", (int*)&aim.aim_key, akeys, 4);

            static const char* bones[] = { "Head", "Neck", "Chest", "Pelvis" };
            ImGui::Combo("Target Region", (int*)&aim.region, bones, 4);

            ImGui::SliderFloat("Smoothing (ms)", &aim.smooth_ms, 0.f, 250.f, "%.0f ms");
            ImGui::SliderFloat("FOV Radius", &aim.fov, 10.f, 600.f, "%.0f px");
            ImGui::SliderFloat("Max Range (m)", &aim.max_range, 25.f, 1000.f, "%.0f");

            ImGui::Checkbox("Lead Moving Targets", &aim.predict);
            if (aim.predict)
                ImGui::SliderFloat("Lead (ms)", &aim.lead_ms, 0.f, 200.f, "%.0f ms");

            ImGui::Checkbox("Auto Calibrate Sensitivity", &aim.auto_calibrate);

            int hc = aim.hit_chance;
            ImGui::SliderInt("Hit Chance (%)", &hc, 0, 100);
            aim.hit_chance = hc;

            ImGui::Checkbox("Closest Bone", &aim.closest_bone);
            ImGui::Checkbox("Bone Randomizer", &aim.bone_random);

            ImGui::SeparatorText("Live");
            char a[40], b[16], c[40], s[96];
            std::snprintf(a, sizeof(a), "%s", dbg.aim_state);
            std::snprintf(b, sizeof(b), "%d", dbg.aim_target_id);
            std::snprintf(c, sizeof(c), "%s", bone_label(dbg.aim_bone));
            std::snprintf(s, sizeof(s), "x %.4f  y %.4f %s", dbg.aim_dpc_x, dbg.aim_dpc_y,
                          dbg.aim_calibrating ? "(measuring...)" :
                          (dbg.aim_calibrated ? "(calibrated)" : "(default)"));
            ImGui::Text("State:   %s%s", a, dbg.aim_hot ? " (hot)" : "");
            ImGui::Text("Target:  %s", b);
            ImGui::Text("Bone:    %s", c);
            ImGui::Text("Scale:   %s", s);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Visuals")) {
            ImGui::Checkbox("Enable ESP", &esp.enabled);
            ImGui::Checkbox("Box", &esp.box);
            ImGui::Checkbox("Skeleton", &esp.skeleton);
            ImGui::Checkbox("Head Dot", &esp.head_dot);
            ImGui::Checkbox("Tracers", &esp.tracers);

            ImGui::SeparatorText("Filters");
            ImGui::Checkbox("Team Check", &esp.team_check);
            ImGui::Checkbox("Show Dead", &esp.show_dead);
            ImGui::Checkbox("Show Local", &esp.draw_local);
            ImGui::SliderFloat("Max Distance", &esp.max_distance, 50.f, 10000.f, "%.0f m");

            ImGui::SeparatorText("Info");
            ImGui::Checkbox("Name", &esp.name);
            ImGui::Checkbox("Clan Tag", &esp.clan);
            ImGui::Checkbox("Class / Role", &esp.role);
            ImGui::Checkbox("Distance", &esp.distance);
            ImGui::Checkbox("Health Bar", &esp.health_bar);
            ImGui::Checkbox("HP Number", &esp.health_num);

            ImGui::SeparatorText("Live");
            ImGui::Text("Entities: %d", dbg.entity_count);
            ImGui::Text("Drawn:    %d", dbg.drawn_count);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::SeparatorText("Session");
    if (ImGui::Button("Unload & Detach", ImVec2(150.f, 26.f)))
        unload_requested = true;

    ImGui::End();
}

// ---------------------------------------------------------------------------
// ESP overlay renderer: draws EspDraw boxes/texts/lines/circles onto the
// background draw list.
// ---------------------------------------------------------------------------
inline void draw_esp(ImDrawList* dl, const EspDraw& d) {
    if (!dl) return;

    for (const auto& b : d.boxes) {
        if (b.filled) continue;
        const float t = (b.thickness > 0.f ? b.thickness : 1.f) + 1.4f;
        dl->AddRect(ImVec2(b.x1 + 1.f, b.y1 + 1.f), ImVec2(b.x2 + 1.f, b.y2 + 1.f),
                    IM_COL32(4, 4, 6, 96), b.rounding, 0, t);
    }
    for (const auto& l : d.lines) {
        const float t = (l.thickness > 0.f ? l.thickness : 1.f) + 1.0f;
        dl->AddLine(ImVec2(l.x1 + 1.f, l.y1 + 1.f), ImVec2(l.x2 + 1.f, l.y2 + 1.f),
                    IM_COL32(4, 4, 6, 96), t);
    }
    for (const auto& g : d.grads) {
        const ImU32 c0 = ImGui::ColorConvertFloat4ToU32(ImVec4(g.r1, g.g1, g.b1, g.a1 * 0.22f));
        const ImU32 c1 = ImGui::ColorConvertFloat4ToU32(ImVec4(g.r2, g.g2, g.b2, g.a2 * 0.22f));
        dl->AddRectFilledMultiColor(ImVec2(g.x1 - 1.5f, g.y1 - 1.5f),
                                    ImVec2(g.x2 + 1.5f, g.y2 + 1.5f), c0, c0, c1, c1);
    }
    for (const auto& g : d.grads) {
        const ImU32 c0 = ImGui::ColorConvertFloat4ToU32(ImVec4(g.r1, g.g1, g.b1, g.a1));
        const ImU32 c1 = ImGui::ColorConvertFloat4ToU32(ImVec4(g.r2, g.g2, g.b2, g.a2));
        dl->AddRectFilledMultiColor(ImVec2(g.x1, g.y1), ImVec2(g.x2, g.y2), c0, c0, c1, c1);
    }
    for (const auto& t : d.tris) {
        dl->AddTriangleFilled(ImVec2(t.x1, t.y1), ImVec2(t.x2, t.y2), ImVec2(t.x3, t.y3),
            ImGui::ColorConvertFloat4ToU32(ImVec4(t.r, t.g, t.b, t.a)));
    }
    for (const auto& c : d.circles) {
        const ImU32 col = ImGui::ColorConvertFloat4ToU32(ImVec4(c.r, c.g, c.b, c.a));
        if (c.filled) dl->AddCircleFilled(ImVec2(c.x, c.y), c.radius, col, 28);
        else          dl->AddCircle(ImVec2(c.x, c.y), c.radius, col, 28,
                                    c.thickness > 0.f ? c.thickness : 1.f);
    }
    for (const auto& l : d.lines) {
        const ImU32 col = ImGui::ColorConvertFloat4ToU32(ImVec4(l.r, l.g, l.b, l.a));
        dl->AddLine(ImVec2(l.x1, l.y1), ImVec2(l.x2, l.y2), col,
                    l.thickness > 0.f ? l.thickness : 1.f);
    }
    for (const auto& b : d.boxes) {
        const ImU32 col = ImGui::ColorConvertFloat4ToU32(ImVec4(b.r, b.g, b.b, b.a));
        if (b.filled) {
            dl->AddRectFilled(ImVec2(b.x1, b.y1), ImVec2(b.x2, b.y2), col, b.rounding);
        } else {
            dl->AddRect(ImVec2(b.x1, b.y1), ImVec2(b.x2, b.y2), col, b.rounding, 0,
                        b.thickness > 0.f ? b.thickness : 1.f);
        }
    }
    for (const auto& t : d.texts) {
        if (!t.buf[0]) continue;
        const ImU32 col = ImGui::ColorConvertFloat4ToU32(ImVec4(t.r, t.g, t.b, t.a));
        const ImVec2 size = ImGui::CalcTextSize(t.buf);
        float x = t.x;
        if (t.centered) x -= size.x * 0.5f;
        if (t.boxed) {
            dl->AddRectFilled(ImVec2(x - 4.f, t.y - 2.f),
                              ImVec2(x + size.x + 4.f, t.y + size.y + 2.f),
                              IM_COL32(8, 8, 11, 190), 3.f);
            dl->AddRect(ImVec2(x - 4.f, t.y - 2.f),
                        ImVec2(x + size.x + 4.f, t.y + size.y + 2.f),
                        IM_COL32(44, 40, 48, 190), 3.f, 0, 1.f);
        }
        dl->AddText(ImVec2(x + 1.f, t.y + 1.f), IM_COL32(4, 4, 6, 170), t.buf);
        dl->AddText(ImVec2(x, t.y), col, t.buf);
    }
}

// ---------------------------------------------------------------------------
// Aimbot FOV ring
// ---------------------------------------------------------------------------
inline void draw_fov_circle(ImDrawList* dl, int w, int h, const AimbotConfig& aim) {
    if (!aim.enabled) return;
    const float r = std::max(4.f, aim.fov);
    const ImVec2 c(w * 0.5f, h * 0.5f);
    dl->AddCircle(c, r, IM_COL32(225, 228, 236, 255), 128, 1.5f);
}

