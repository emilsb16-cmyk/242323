// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once
#include <vector>
#include <string>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <algorithm>
#include "../util/math.hpp"
#include "../game/sdk.hpp"

struct ImDrawList;

struct EspConfig {
    bool enabled = true;

    bool box = true;
    int box_style = 0;
    bool box_fill = false;
    float box_rounding = 0.f;

    bool skeleton = true;
    bool skeleton_limbs = true;
    bool head_circle = true;
    float skel_distance = 0.f;

    bool head_dot = false;
    bool cat_ears = false;

    bool clan = true;
    bool name = true;
    bool role = true;
    bool vehicle = true;
    bool distance = true;
    bool weapon = true;
    bool health_num = true;
    bool weapon_icon = true;

    bool health_bar = true;
    float hp_bar_width = 4.f;
    bool hp_gradient = true;
    int hp_thresh_high = 60;
    int hp_thresh_mid = 30;
    float hp_high[4] = { 0.36f, 0.86f, 0.45f, 1.f };
    float hp_mid[4]  = { 0.96f, 0.80f, 0.25f, 1.f };
    float hp_low[4]  = { 0.95f, 0.30f, 0.28f, 1.f };

    bool tracers = false;
    int tracer_origin = 0;

    // Off-screen direction arrows.
    bool  arrows = false;
    float arrow_size = 13.f;
    float arrow_color[4] = { 0.90f, 0.92f, 0.97f, 1.f };

    bool team_check = false;
    bool show_dead = false;
    bool draw_local = false;
    float max_distance = 1500.f;
    float line_w = 1.5f;

    // Ground loot removed - ESP is players only now.

    float color[4] = { 0.85f, 0.35f, 0.72f, 1.0f };
    float local_color[4] = { 0.38f, 0.68f, 0.96f, 1.f };
    bool  override_element_colors = false;
    float box_color[4]        = { 0.85f, 0.35f, 0.72f, 1.f };
    float box_color2[4]       = { 0.38f, 0.68f, 0.96f, 1.f };
    float skel_color[4]       = { 0.96f, 0.97f, 0.99f, 1.f };
    float skel_color2[4]      = { 0.90f, 0.92f, 0.96f, 1.f };
    float head_dot_color[4]   = { 0.72f, 0.56f, 0.38f, 1.f };
    float head_dot_color2[4]  = { 0.85f, 0.60f, 0.34f, 1.f };
    float view_angle_col[4]   = { 0.46f, 0.42f, 0.68f, 1.f };
    bool  radar_enabled = false;
    float radar_size    = 170.f;
    float radar_range   = 250.f;
    bool  radar_names   = false;
    bool  radar_dist    = true;
    bool  radar_rotate  = true;
    float radar_x       = -1.f;
    float radar_y       = 24.f;

    bool role_filter[7] = { true, true, true, true, true, true, true };
    float role_color[7][4] = {
        { 0.45f, 0.85f, 0.62f, 1.f },
        { 0.42f, 0.90f, 0.34f, 1.f },
        { 1.00f, 0.32f, 0.22f, 1.f },
        { 0.30f, 0.58f, 1.00f, 1.f },
        { 1.00f, 0.48f, 0.82f, 1.f },
        { 0.42f, 0.86f, 0.95f, 1.f },
        { 0.95f, 0.90f, 0.42f, 1.f },
    };
};

struct EspDraw {
    struct Box { float x1, y1, x2, y2; float r, g, b, a; float thickness; bool filled; float rounding = 0.f; };
    struct Text { float x, y; char buf[96]; float r, g, b, a; bool centered; bool boxed; float size = 0.f; };
    struct Line { float x1, y1, x2, y2; float r, g, b, a; float thickness; };
    struct Circle { float x, y, radius; float r, g, b, a; float thickness; bool filled; };
    struct Tri { float x1, y1, x2, y2, x3, y3; float r, g, b, a; };
    struct Grad { float x1, y1, x2, y2; float r1, g1, b1, a1; float r2, g2, b2, a2; };
    struct Img { float x, y, w, h; float a; char item[40]; };

    std::vector<Box> boxes;
    std::vector<Text> texts;
    std::vector<Line> lines;
    std::vector<Circle> circles;
    std::vector<Tri> tris;
    std::vector<Grad> grads;
    std::vector<Img> imgs;

    int skel_drawn = 0;
    int skel_no_data = 0;
    int skel_proj = 0;
    int skel_range = 0;
    int skel_refonly = 0;
    int skip_local = 0;
    int skip_dead = 0;
    int skip_team = 0;
    int skip_dist = 0;
    int skip_role = 0;
    int skip_w2s = 0;
};

inline void weapon_label(const char* id, char* out, size_t cap) {
    out[0] = 0;
    if (!id || !id[0] || cap < 2) return;
    size_t n = 0;
    for (; id[n] && n < 22 && n < cap - 1; n++) {
        char c = id[n];
        if (c == '_') break;
        if (c >= 'a' && c <= 'z') c = (char)(c - 32);
        out[n] = c;
    }
    out[n] = 0;
}

class Esp {
public:
    void build(EspDraw& d, const std::vector<Entity>& entities, const Vec3& local_pos,
               const Matrix4x4& view, int w, int h, const EspConfig& cfg) const {
        d.boxes.clear();
        d.texts.clear();
        d.lines.clear();
        d.circles.clear();
        d.tris.clear();
        d.grads.clear();
        d.imgs.clear();
        d.skel_drawn = d.skel_no_data = d.skel_proj = d.skel_range = d.skel_refonly = 0;
        d.skip_local = d.skip_dead = d.skip_team = d.skip_dist = d.skip_role = d.skip_w2s = 0;
        if (!cfg.enabled) return;

        const size_t n = entities.size();
        if (d.lines.capacity() < n * 8)   d.lines.reserve(n * 8);
        if (d.texts.capacity() < n * 8)   d.texts.reserve(n * 8);
        if (d.boxes.capacity() < n * 4)   d.boxes.reserve(n * 4);
        if (d.circles.capacity() < n * 2) d.circles.reserve(n * 2);
        if (d.tris.capacity() < n * 4)    d.tris.reserve(n * 4);
        if (d.grads.capacity() < n * 8)   d.grads.reserve(n * 8);
        if (d.imgs.capacity() < n)        d.imgs.reserve(n);

        const float maxd = cfg.max_distance > 1.f ? cfg.max_distance : 600.f;
        const float fw = (float)w, fh = (float)h;
        const float line_w = std::max(1.f, cfg.line_w);
        const float th_high = (float)cfg.hp_thresh_high / 100.f;
        const float th_mid = (float)cfg.hp_thresh_mid / 100.f;

        int local_team = 0;
        bool have_local = false;
        for (const auto& e : entities) {
            if (e.local) { local_team = e.team; have_local = true; break; }
        }

        auto snap = [](float v) { return std::floorf(v + 0.5f); };

        for (const auto& e : entities) {
            if (e.local && !cfg.draw_local) { d.skip_local++; continue; }
            if (e.dead && !cfg.show_dead) { d.skip_dead++; continue; }
            if (cfg.team_check && have_local && !e.local && e.team == local_team) { d.skip_team++; continue; }

            const float dist = local_pos.distance(e.position);
            if (dist > maxd || dist < 0.01f) { d.skip_dist++; continue; }

            const float* col = cfg.color;
            if (e.local) col = cfg.local_color;
            else if (e.role >= 0 && e.role < 7 && cfg.role_filter[e.role]) col = cfg.role_color[e.role];
            else if (e.role >= 0 && e.role < 7) { d.skip_role++; continue; }

            float alpha = col[3];
            if (e.local) alpha *= 0.6f;

            Vec2 feet_s, head_s;
            if (!world_to_screen(e.position, feet_s, view, w, h)) { d.skip_w2s++; continue; }

            Vec3 top{ e.position.x, e.position.y + e.height, e.position.z };
            if (e.in_vehicle) {
                if (e.has_skeleton && e.spine.size() == 6 && std::isfinite(e.spine.back().y))
                    top = e.spine.back();
                else
                    top = Vec3{ e.position.x, e.position.y + e.height * 0.80f, e.position.z };
            }
            if (!world_to_screen(top, head_s, view, w, h)) { d.skip_w2s++; continue; }

            float height = fabsf(feet_s.y - head_s.y);
            if (height < 4.f) height = 4.f;
            float width = (e.height > 0.1f) ? height * (float)(2.0 * e.radius / e.height) : height * 0.5f;
            if (e.in_vehicle) width *= 1.35f;
            if (width < 3.f) width = 3.f;

            float x1 = snap(head_s.x - width * 0.5f);
            float y1 = snap(head_s.y);
            float x2 = snap(head_s.x + width * 0.5f);
            float y2 = snap(feet_s.y);
            if (x2 - x1 < 1.f) x2 = x1 + 1.f;
            if (y2 - y1 < 1.f) y2 = y1 + 1.f;

            if (y1 > fh + 200.f || y2 < -200.f) continue;
            if (x2 < -200.f || x1 > fw + 200.f) continue;

            const float cx = snap((x1 + x2) * 0.5f);
            const float half_w = width * 0.5f;

            if (cfg.tracers) {
                const float ox = fw * 0.5f;
                const float oy = (cfg.tracer_origin == 1) ? fh * 0.5f : fh;
                d.lines.push_back({ ox, oy, cx, y2, col[0], col[1], col[2], alpha * 0.75f, line_w * 0.8f });
            }

            if (cfg.health_bar && e.health >= 0.f) {
                const float denom = (e.max_health > 1.f) ? e.max_health : 100.f;
                float ratio = e.health / denom;
                ratio = std::min(1.f, std::max(0.f, ratio));

                const float bar_w = std::min(std::max(1.f, cfg.hp_bar_width), 6.f);
                const float bx2 = x1 - 4.f;
                const float bx1 = bx2 - bar_w;
                const float full_h = y2 - y1;

                d.boxes.push_back({ bx1 - 1.f, y1 - 1.f, bx2 + 1.f, y2 + 1.f, 0.f, 0.f, 0.f, 0.95f, 1.f, true, 0.f });
                d.boxes.push_back({ bx1, y1, bx2, y2, 0.216f, 0.227f, 0.267f, 0.95f, 0.f, true, 0.f });

                const float bar_h = full_h * ratio;
                if (bar_h >= 1.f) {
                    float r, g, b;
                    if (!cfg.hp_gradient) {
                        const float* pick = cfg.hp_high;
                        if (ratio < th_high) {
                            pick = cfg.hp_low;
                            if (ratio >= std::min(th_high, th_mid)) pick = cfg.hp_mid;
                        }
                        r = pick[0]; g = pick[1]; b = pick[2];
                    } else {
                        float t = 0.f;
                        const float* a3 = cfg.hp_low;
                        const float* b3 = cfg.hp_mid;
                        if (ratio >= th_high) { t = 1.f; a3 = cfg.hp_mid; b3 = cfg.hp_high; }
                        else if (ratio >= th_mid) {
                            t = (th_high > th_mid) ? (ratio - th_mid) / (th_high - th_mid) : 1.f;
                            a3 = cfg.hp_mid; b3 = cfg.hp_high;
                        } else {
                            t = (th_mid > 0.f) ? ratio / th_mid : 1.f;
                        }
                        r = a3[0] + (b3[0] - a3[0]) * t;
                        g = a3[1] + (b3[1] - a3[1]) * t;
                        b = a3[2] + (b3[2] - a3[2]) * t;
                    }
                    d.boxes.push_back({ bx1, y2 - bar_h, bx2, y2, r, g, b, 1.f, 0.f, true, 0.f });
                }
            }

            const bool skel_range_ok = !(cfg.skel_distance >= 1.f && dist > cfg.skel_distance);
            if (!skel_range_ok) {
                d.skel_range++;
            } else if (cfg.skeleton && height >= 2.f) {
                const float* sc = cfg.override_element_colors ? (e.local ? cfg.skel_color2 : cfg.skel_color) : col;
                auto line = [&](float ax, float ay, float bx, float by, float th) {
                    d.lines.push_back({ ax, ay, bx, by, sc[0], sc[1], sc[2], alpha, th });
                };

                const size_t lines_before = d.lines.size();
                const size_t circ_before = d.circles.size();

                if (e.sb_ok) {
                    Vec2 p[23];
                    bool v[23];
                    for (int i = 0; i < 23; i++)
                        v[i] = ((e.sb_ok >> i) & 1) != 0 && world_to_screen(e.sb[i], p[i], view, w, h);
                    for (int k = 0; k < 21; k++) {
                        if (!cfg.skeleton_limbs && k >= 3) break;
                        const int a = kSkelPairs[k][0], b2 = kSkelPairs[k][1];
                        if (!v[a] || !v[b2]) continue;
                        if (e.sb[a].distance(e.sb[b2]) < 0.005f) continue;
                        line(p[a].x, p[a].y, p[b2].x, p[b2].y, line_w);
                    }
                    const int hi = v[4] ? 4 : 3;
                    if (v[hi]) {
                        if (cfg.head_circle) {
                            const float seg = (v[4] && v[3]) ? std::fabs(p[4].y - p[3].y) : height * 0.18f;
                            float rad = std::max(seg * 0.85f, width * 0.14f);
                            rad = std::max(3.f, std::min(rad, 24.f));
                            d.circles.push_back({ p[hi].x, p[hi].y, rad, sc[0], sc[1], sc[2], alpha, line_w, false });
                        } else {
                            line(p[hi].x - width * 0.16f, p[hi].y, p[hi].x + width * 0.16f, p[hi].y, line_w);
                        }
                    }
                }

                const size_t lines_after = d.lines.size() - lines_before;
                const bool drew_ref = lines_after >= 2 ||
                                      (d.circles.size() > circ_before && lines_after >= 1);
                if (drew_ref) d.skel_refonly++;

                const bool synth_ok = e.has_skeleton && e.spine.size() == 6 &&
                                      (!e.in_vehicle || e.has_limbs);
                if (!drew_ref && !synth_ok) d.skel_no_data++;

                if (!drew_ref && synth_ok) {
                    Vec2 pts[6];
                    bool v[6];
                    int nproj = 0;
                    for (int i = 0; i < 6; i++) {
                        v[i] = world_to_screen(e.spine[(size_t)i], pts[i], view, w, h);
                        if (v[i]) nproj++;
                    }
                    if (nproj < 2) d.skel_proj++;
                    if (nproj >= 2) {
                        d.skel_drawn++;

                        for (int i = 1; i < 6; i++) {
                            if (!v[i - 1] || !v[i]) continue;
                            if (e.spine[(size_t)i].distance(e.spine[(size_t)i - 1]) < 0.005f) continue;
                            line(pts[i - 1].x, pts[i - 1].y, pts[i].x, pts[i].y, line_w);
                        }

                        if (!e.has_limbs && v[2] && v[3] &&
                            (std::fabs(pts[2].x - pts[3].x) > 1.f || std::fabs(pts[2].y - pts[3].y) > 1.f)) {
                            line(pts[2].x - width * 0.30f, pts[2].y, pts[2].x + width * 0.30f, pts[2].y, line_w * 0.9f);
                        }

                        const int hi = v[5] ? 5 : (v[4] ? 4 : 3);
                        if (v[hi]) {
                            if (cfg.head_circle) {
                                const float seg = (v[5] && v[4]) ? std::fabs(pts[5].y - pts[4].y) : height * 0.18f;
                                float rad = std::max(seg * 0.85f, width * 0.14f);
                                rad = std::max(3.f, std::min(rad, 24.f));
                                d.circles.push_back({ pts[hi].x, pts[hi].y, rad, col[0], col[1], col[2], alpha, line_w, false });
                            } else {
                                line(pts[hi].x - width * 0.16f, pts[hi].y, pts[hi].x + width * 0.16f, pts[hi].y, line_w);
                            }
                        }

                        if (cfg.skeleton_limbs) {
                            if (e.has_limbs) {
                                const Vec3* chains[4][3] = {
                                    { &e.arm_l[0], &e.arm_l[1], &e.arm_l[2] },
                                    { &e.arm_r[0], &e.arm_r[1], &e.arm_r[2] },
                                    { &e.leg_l[0], &e.leg_l[1], &e.leg_l[2] },
                                    { &e.leg_r[0], &e.leg_r[1], &e.leg_r[2] },
                                };
                                const int nchains = 4;
                                for (int ci = 0; ci < nchains; ci++) {
                                    const Vec3** chain = chains[ci];
                                    Vec2 lp[3];
                                    if (!world_to_screen(*chain[0], lp[0], view, w, h)) continue;
                                    if (!world_to_screen(*chain[1], lp[1], view, w, h)) continue;
                                    if (!world_to_screen(*chain[2], lp[2], view, w, h)) continue;
                                    line(lp[0].x, lp[0].y, lp[1].x, lp[1].y, line_w);
                                    line(lp[1].x, lp[1].y, lp[2].x, lp[2].y, line_w);
                                }
                                Vec2 root;
                                if (v[3] && world_to_screen(e.arm_l[0], root, view, w, h)) line(pts[3].x, pts[3].y, root.x, root.y, line_w * 0.85f);
                                if (v[3] && world_to_screen(e.arm_r[0], root, view, w, h)) line(pts[3].x, pts[3].y, root.x, root.y, line_w * 0.85f);
                                if (v[0] && world_to_screen(e.leg_l[0], root, view, w, h)) line(pts[0].x, pts[0].y, root.x, root.y, line_w * 0.85f);
                                if (v[0] && world_to_screen(e.leg_r[0], root, view, w, h)) line(pts[0].x, pts[0].y, root.x, root.y, line_w * 0.85f);
                            } else if (!e.in_vehicle && v[0]) {
                                const float hipx = pts[0].x, hipy = pts[0].y;
                                line(hipx - width * 0.11f, hipy, feet_s.x - width * 0.10f, feet_s.y, line_w * 0.9f);
                                line(hipx + width * 0.11f, hipy, feet_s.x + width * 0.10f, feet_s.y, line_w * 0.9f);
                            }
                        }
                    }
                }
            }

            if (cfg.cat_ears && y1 > -100.f && height >= 14.f) {
                const float er = std::max(6.f, width * 0.30f);
                const float base = y1 + 1.f;
                auto ear = [&](float tipx, float innerx) {
                    const float tx = tipx, ty = base - er * 1.5f;
                    const float ax = innerx, ay = base + er * 0.2f;
                    const float bx = tipx + (innerx - tipx) * 0.9f, by = base + er * 0.2f;
                    d.tris.push_back({ tx, ty, ax, ay, bx, by, 0.f, 0.f, 0.f, 0.9f });
                    const float gx = (tx + ax + bx) / 3.f, gy = (ty + ay + by) / 3.f;
                    const float p1x = gx + (tx - gx) * 0.78f, p1y = gy + (ty - gy) * 0.78f;
                    const float p2x = gx + (ax - gx) * 0.78f, p2y = gy + (ay - gy) * 0.78f;
                    const float p3x = gx + (bx - gx) * 0.78f, p3y = gy + (by - gy) * 0.78f;
                    d.tris.push_back({ p1x, p1y, p2x, p2y, p3x, p3y, col[0], col[1], col[2], alpha });
                };
                ear(cx - width * 0.10f, cx - width * 0.38f);
                ear(cx + width * 0.10f, cx + width * 0.38f);
            }

            if (cfg.box) {
                const float* bc = cfg.override_element_colors ? (e.local ? cfg.box_color2 : cfg.box_color) : col;
                if (cfg.box_fill) {
                    d.boxes.push_back({ x1, y1, x2, y2, bc[0], bc[1], bc[2], 0.10f, 0.f, true, cfg.box_rounding });
                }

                // Vertical tone. Picking two colors in the menu runs the box
                // red-to-blue; otherwise the role color fades as it drops.
                float bot[3];
                if (cfg.override_element_colors) {
                    bot[0] = cfg.box_color2[0];
                    bot[1] = cfg.box_color2[1];
                    bot[2] = cfg.box_color2[2];
                } else {
                    bot[0] = bc[0] * 0.72f;
                    bot[1] = bc[1] * 0.72f;
                    bot[2] = bc[2] * 0.72f;
                }

                const bool brackets = (cfg.box_style == 0);
                const float bw = std::max(2.f, x2 - x1);
                const float bh = std::max(2.f, y2 - y1);
                const float ax = brackets ? std::min(std::max(4.f, bw * 0.32f), 20.f) : bw;
                const float ay = brackets ? std::min(std::max(5.f, bh * 0.30f), 26.f) : bh;
                const float lw = std::max(1.f, line_w);

                auto arm = [&](float qx1, float qy1, float qx2, float qy2,
                               const float* top, const float* low) {
                    d.grads.push_back({ qx1, qy1, qx2, qy2,
                                        top[0], top[1], top[2], alpha,
                                        low[0], low[1], low[2], alpha });
                };

                // Flat arms keep their own tone; uprights carry the gradient.
                arm(x1, y1, x1 + ax, y1 + lw, bc, bc);
                arm(x2 - ax, y1, x2, y1 + lw, bc, bc);
                arm(x1, y2 - lw, x1 + ax, y2, bot, bot);
                arm(x2 - ax, y2 - lw, x2, y2, bot, bot);
                arm(x1, y1, x1 + lw, y1 + ay, bc, bot);
                arm(x2 - lw, y1, x2, y1 + ay, bc, bot);
                arm(x1, y2 - ay, x1 + lw, y2, bc, bot);
                arm(x2 - lw, y2 - ay, x2, y2, bc, bot);
            }

            if (cfg.head_dot) {
                const float* hc = cfg.override_element_colors ? cfg.head_dot_color2 : col;
                const float rr = std::max(3.f, std::min(height * 0.10f, 9.f));
                d.circles.push_back({ cx, y1 + rr, rr, hc[0], hc[1], hc[2], alpha, 0.f, true });
                d.circles.push_back({ cx, y1 + rr, rr, 0.f, 0.f, 0.f, 0.86f, 1.4f, false });
            }

            const bool near_full = height >= 18.f;
            const bool near_mid = height >= 10.f;

            EspDraw::Text rows[8];
            int nrows = 0;
            auto add_row = [&](const char* s, float r, float g, float b, float size) {
                EspDraw::Text& t = rows[nrows++];
                t.r = r; t.g = g; t.b = b; t.size = size;
                snprintf(t.buf, sizeof(t.buf), "%s", s);
            };

            if (cfg.name) {
                char nb[64];
                if (e.local) snprintf(nb, sizeof(nb), "YOU");
                else if (!e.name.empty()) snprintf(nb, sizeof(nb), "%s", e.name.c_str());
                else if (e.id != 0) snprintf(nb, sizeof(nb), "#%d", e.id);
                else nb[0] = 0;
                if (nb[0]) add_row(nb, 1.f, 1.f, 1.f, 19.f);
            }
            if (cfg.role && near_mid && e.role >= 0 && e.role < 7) {
                const char* rn = GameSDK::role_name(e.role);
                if (rn && rn[0]) add_row(rn, col[0], col[1], col[2], 0.f);
            }
            if (cfg.distance) {
                char db[32];
                snprintf(db, sizeof(db), "%d m", (int)(dist + 0.5f));
                add_row(db, 0.92f, 0.92f, 0.94f, 0.f);
            }
            if (cfg.weapon && near_full && !e.item.empty()) {
                char shown[40];
                weapon_label(e.item.c_str(), shown, sizeof(shown));
                if (shown[0]) add_row(shown, 1.f, 1.f, 1.f, 0.f);
            }
            if (cfg.health_num && near_full && e.health >= 0.f) {
                char hb[32];
                snprintf(hb, sizeof(hb), "HP: %d", (int)(e.health + 0.5f));
                add_row(hb, 1.f, 1.f, 1.f, 0.f);
            }
            if (cfg.clan && near_full && !e.clan.empty())
                add_row(e.clan.c_str(), col[0], col[1], col[2], 0.f);
            if (cfg.vehicle && near_full && e.in_vehicle)
                add_row("IN VEHICLE", 0.72f, 0.86f, 1.f, 0.f);

            float total = 0.f;
            for (int i = 0; i < nrows; i++)
                total += (rows[i].size > 0.f ? rows[i].size : 14.f) + 3.f;
            float ty = y1 - 5.f - total;
            for (int i = 0; i < nrows; i++) {
                rows[i].x = cx;
                rows[i].y = ty;
                rows[i].a = 0.99f;
                rows[i].centered = true;
                rows[i].boxed = false;
                d.texts.push_back(rows[i]);
                ty += (rows[i].size > 0.f ? rows[i].size : 14.f) + 3.f;
            }

            if (cfg.weapon_icon && !e.item.empty()) {
                EspDraw::Img im{};
                im.x = cx;              // centre; the width follows the sprite
                im.y = y2 + 4.f;
                im.h = std::max(16.f, std::min(30.f, height * 0.22f));
                im.w = 0.f;
                im.a = 0.95f;
                snprintf(im.item, sizeof(im.item), "%s", e.item.c_str());
                d.imgs.push_back(im);
            }
        }
    }
};

// Off-screen direction arrows. On-screen targets are left alone; anything that
// projects outside the viewport (or sits behind the camera) gets a chevron on a
// ring around the crosshair that points the short way to them.
inline int build_arrows(EspDraw& d, const std::vector<Entity>& entities,
                        const Vec3& cam_pos, const Vec3& cam_right, const Vec3& cam_up,
                        const Vec3& cam_fwd, const Matrix4x4& view, int w, int h,
                        const EspConfig& cfg) {
    if (!cfg.arrows) return 0;

    const float fw = (float)w, fh = (float)h;
    const Vec2 c{ fw * 0.5f, fh * 0.5f };
    const float ring = std::min(fw, fh) * 0.36f;
    const float margin = 26.f;
    const float size = std::max(7.f, std::min(26.f, cfg.arrow_size));
    const float maxd = cfg.max_distance > 1.f ? cfg.max_distance : 600.f;
    const float* cc = cfg.arrow_color;

    int drawn = 0;
    for (const auto& e : entities) {
        if (e.local && !cfg.draw_local) continue;
        if (e.dead && !cfg.show_dead) continue;
        const float dist = cam_pos.distance(e.position);
        if (dist > maxd || dist < 1.f) continue;

        Vec3 t = e.head;
        if (!std::isfinite(t.x) || !std::isfinite(t.y) || !std::isfinite(t.z))
            t = Vec3{ e.position.x, e.position.y + e.height * 0.85f, e.position.z };

        float dx = 0.f, dy = 0.f;
        bool behind = false;
        Vec2 s;
        if (world_to_screen(t, s, view, w, h)) {
            if (s.x > -margin && s.x < fw + margin && s.y > -margin && s.y < fh + margin)
                continue;                       // already visible
            dx = s.x - c.x;
            dy = s.y - c.y;
        } else {
            const Vec3 v{ t.x - cam_pos.x, t.y - cam_pos.y, t.z - cam_pos.z };
            const float rx = v.dot(cam_right);
            const float uy = v.dot(cam_up);
            const float fz = v.dot(cam_fwd);
            behind = fz <= 0.1f;
            // Behind the camera the projection flips; drive the arrow from the
            // camera-space angle so it still points to the right shoulder.
            if (std::fabs(rx) < 1e-3f && std::fabs(uy) < 1e-3f) {
                dx = 1.f; dy = 0.f;
            } else {
                dx = rx;
                dy = -uy;
                if (behind && std::fabs(fz) > 1e-3f) {
                    dx = rx;
                    dy = -uy;
                }
            }
        }

        float len = std::sqrt(dx * dx + dy * dy);
        if (!(len > 1e-4f)) { dx = 0.f; dy = -1.f; len = 1.f; }
        dx /= len; dy /= len;

        Vec2 p{ c.x + dx * ring, c.y + dy * ring };
        p.x = std::max(margin, std::min(fw - margin, p.x));
        p.y = std::max(margin, std::min(fh - margin, p.y));

        const float px = -dy, py = dx;
        const Vec2 tip{ p.x + dx * size, p.y + dy * size };
        const Vec2 b0{ p.x - dx * size * 0.45f + px * size * 0.66f,
                       p.y - dy * size * 0.45f + py * size * 0.66f };
        const Vec2 b1{ p.x - dx * size * 0.45f - px * size * 0.66f,
                       p.y - dy * size * 0.45f - py * size * 0.66f };

        const float a = std::min(1.f, cc[3]);
        d.tris.push_back({ tip.x, tip.y, b0.x, b0.y, b1.x, b1.y,
                           cc[0], cc[1], cc[2], a * 0.22f });
        d.lines.push_back({ tip.x, tip.y, b0.x, b0.y, cc[0], cc[1], cc[2], a, 1.8f });
        d.lines.push_back({ b0.x, b0.y, b1.x, b1.y, cc[0], cc[1], cc[2], a, 1.8f });
        d.lines.push_back({ b1.x, b1.y, tip.x, tip.y, cc[0], cc[1], cc[2], a, 1.8f });

        // Distance under the chevron once the target is far enough to matter.
        if (dist >= 25.f) {
            EspDraw::Text tx{};
            tx.x = p.x;
            tx.y = p.y + size * 1.15f;
            tx.r = cc[0]; tx.g = cc[1]; tx.b = cc[2]; tx.a = a * 0.9f;
            tx.centered = true;
            std::snprintf(tx.buf, sizeof(tx.buf), "%d m", (int)(dist + 0.5f));
            d.texts.push_back(tx);
        }
        drawn++;
    }
    return drawn;
}
