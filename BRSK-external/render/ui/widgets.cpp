// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

// ROB RUN // menu widget layer.
//
// Everything is painted straight onto the ImGui draw list.  Rows have no
// permanent plate: the only fill that appears is a faint hover bed, which
// keeps a long settings list from looking like a stack of buttons.
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif

#include "widgets.hpp"

#include "imgui_internal.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace rui {

namespace {

std::unordered_map<ImGuiID, float> g_anim;

struct CardState {
    ImDrawList* dl = nullptr;
    float x0 = 0.f;
    float x1 = 0.f;
    float y  = 0.f;
    float bottom = 0.f;

    float row_x0 = 0.f;
    float row_x1 = 0.f;

    int   col = 0;             // 0 single, 1 left, 2 right
    float col_top = 0.f;
    float col_mid = 0.f;
    float col_left_bottom = 0.f;
    float col_bottom = 0.f;

    float kv_h = 24.f;

    const char* id = nullptr;
};

std::vector<CardState> g_cards;

ImFont* pick(ImFont* f) {
    if (f) return f;
    ImFontAtlas* atlas = ImGui::GetIO().Fonts;
    if (atlas && atlas->Fonts.Size > 0) return atlas->Fonts[0];
    return ImGui::GetFont();
}

float anim(ImGuiID id, float target, float speed) {
    float& v = g_anim[id];
    const float dt = std::min(ImGui::GetIO().DeltaTime, 0.1f);
    v += (target - v) * (1.f - std::exp(-speed * dt));
    if (std::fabs(v - target) < 0.001f) v = target;
    return v;
}

// One invisible button carved out of the draw space.  Everything in the menu
// is positioned by hand, so this is the only place ImGui hit testing happens.
bool hit_rect(const char* id, ImVec2 a, ImVec2 b, bool* hovered = nullptr, bool* held = nullptr) {
    if (b.x <= a.x || b.y <= a.y) return false;
    ImGui::SetCursorScreenPos(ImVec2(a.x + origin.x, a.y + origin.y));
    ImGui::PushID(id);
    const bool pressed = ImGui::InvisibleButton("##hit", ImVec2(b.x - a.x, b.y - a.y));
    if (hovered) *hovered = ImGui::IsItemHovered();
    if (held)    *held = ImGui::IsItemActive();
    ImGui::PopID();
    return pressed;
}

CardState& card() { return g_cards.back(); }

void row_plate(ImDrawList* dl, float x0, float x1, float y, float h, float heat) {
    if (heat <= 0.01f) return;
    dl->AddRectFilled(ImVec2(x0, y + 3.f), ImVec2(x1, y + h - 3.f),
                      u32(mix(col.field, col.field_hot, heat)), met.row_r);
}

void push_popup_style() {
    ImGui::PushStyleColor(ImGuiCol_PopupBg, col.card);
    ImGui::PushStyleColor(ImGuiCol_Border, col.border);
    ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(col.accent.x, col.accent.y, col.accent.z, 0.22f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(col.accent.x, col.accent.y, col.accent.z, 0.13f));
    ImGui::PushStyleColor(ImGuiCol_Text, col.text_hi);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, col.muted);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.f, 6.f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.f);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 10.f);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7.f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.f, 2.f));
}

void pop_popup_style() {
    ImGui::PopStyleVar(7);
    ImGui::PopStyleColor(6);
}

// Sidebar glyphs, drawn inside a 20 px box centred on (cx, cy).
void nav_glyph(ImDrawList* dl, const char* kind, float cx, float cy, ImU32 c) {
    const char k = (kind && kind[0]) ? kind[0] : 'm';
    if (k == 'a') {                       // crosshair
        dl->AddCircle(ImVec2(cx, cy), 6.5f, c, 24, 1.4f);
        dl->AddLine(ImVec2(cx - 10.f, cy), ImVec2(cx - 7.f, cy), c, 1.4f);
        dl->AddLine(ImVec2(cx + 7.f, cy), ImVec2(cx + 10.f, cy), c, 1.4f);
        dl->AddLine(ImVec2(cx, cy - 10.f), ImVec2(cx, cy - 7.f), c, 1.4f);
        dl->AddLine(ImVec2(cx, cy + 7.f), ImVec2(cx, cy + 10.f), c, 1.4f);
        dl->AddCircleFilled(ImVec2(cx, cy), 1.7f, c, 10);
    } else if (k == 'e') {                // eye
        dl->AddBezierCubic(ImVec2(cx - 9.f, cy), ImVec2(cx - 4.f, cy - 6.f),
                           ImVec2(cx + 4.f, cy - 6.f), ImVec2(cx + 9.f, cy), c, 1.4f);
        dl->AddBezierCubic(ImVec2(cx - 9.f, cy), ImVec2(cx - 4.f, cy + 6.f),
                           ImVec2(cx + 4.f, cy + 6.f), ImVec2(cx + 9.f, cy), c, 1.4f);
        dl->AddCircleFilled(ImVec2(cx, cy), 2.6f, c, 12);
    } else if (k == 'c') {                // car
        dl->AddRect(ImVec2(cx - 9.f, cy - 1.f), ImVec2(cx + 9.f, cy + 6.f), c, 2.f, 0, 1.4f);
        const ImVec2 roof[4] = { { cx - 5.f, cy - 1.f }, { cx - 3.f, cy - 6.f },
                                 { cx + 3.f, cy - 6.f }, { cx + 5.f, cy - 1.f } };
        dl->AddPolyline(roof, 4, c, 0, 1.4f);
        dl->AddCircle(ImVec2(cx - 5.f, cy + 7.f), 2.2f, c, 12, 1.3f);
        dl->AddCircle(ImVec2(cx + 5.f, cy + 7.f), 2.2f, c, 12, 1.3f);
    } else {                              // sliders
        const float xs[3] = { cx + 4.f, cx - 5.f, cx + 1.f };
        for (int i = 0; i < 3; ++i) {
            const float y = cy - 6.f + i * 6.f;
            dl->AddLine(ImVec2(cx - 9.f, y), ImVec2(cx + 9.f, y), c, 1.3f);
            dl->AddCircleFilled(ImVec2(xs[i], y), 2.2f, c, 12);
        }
    }
}

} // namespace

// ---------------------------------------------------------------------------
// text
// ---------------------------------------------------------------------------
void text(ImDrawList* dl, ImFont* font, float x, float y, ImU32 c, const char* s) {
    if (!dl || !s || !s[0]) return;
    ImFont* f = pick(font);
    if (!f) return;
    dl->AddText(f, f->LegacySize, ImVec2(std::floor(x + 0.5f), std::floor(y + 0.5f)), c, s);
}

ImVec2 text_size(ImFont* font, const char* s) {
    ImFont* f = pick(font);
    if (!f || !s) return ImVec2(0.f, 0.f);
    return f->CalcTextSizeA(f->LegacySize, FLT_MAX, 0.f, s);
}

float text_width(ImFont* font, const char* s) { return text_size(font, s).x; }

void text_right(ImDrawList* dl, ImFont* font, float right, float y, ImU32 c, const char* s) {
    text(dl, font, right - text_width(font, s), y, c, s);
}

void text_center(ImDrawList* dl, ImFont* font, float cx, float y, ImU32 c, const char* s) {
    text(dl, font, cx - text_width(font, s) * 0.5f, y, c, s);
}

// ---------------------------------------------------------------------------
// chrome
// ---------------------------------------------------------------------------
void shell(ImDrawList* dl) {
    const ImVec2 a(0.f, 0.f), b(met.win_w, met.win_h);
    const float r = met.radius;

    dl->AddRectFilled(a, b, u32(col.window), r);
    dl->AddRectFilled(ImVec2(1.f, 1.f), ImVec2(met.sidebar, met.win_h - 1.f),
                      u32(col.sidebar), r, ImDrawFlags_RoundCornersLeft);
    dl->AddLine(ImVec2(met.sidebar, 0.f), ImVec2(met.sidebar, met.win_h),
                u32(col.divider), 1.f);
    dl->AddRect(ImVec2(0.5f, 0.5f), ImVec2(b.x - 0.5f, b.y - 0.5f),
                u32(col.border), r, 0, 1.f);
}

void brand(ImDrawList* dl) {
    dl->AddRectFilled(ImVec2(24.f, 26.f), ImVec2(60.f, 62.f), u32(col.accent), 10.f);
    text_center(dl, fonts::display, 42.f, 30.f, u32(col.window), "R");

    const float x = 72.f;
    text(dl, fonts::title, x, 24.f, u32(col.text_hi), "ROB ");
    text(dl, fonts::title, x + text_width(fonts::title, "ROB "), 24.f, u32(col.accent), "RUN");
    text(dl, fonts::micro, x + 1.f, 49.f, u32(col.faint), "EXTERNAL");
}

bool header(ImDrawList* dl, const char* title, bool driver, float fps) {
    text(dl, fonts::display, met.sidebar + 22.f, met.title_y, u32(col.text_hi), title);

    const float cy = 24.f;
    const float close_x = met.win_w - 44.f;
    const bool closed = close_button(dl, close_x, cy);

    char fbuf[24];
    std::snprintf(fbuf, sizeof(fbuf), "%.0f fps", fps);
    const float fx = close_x - 18.f;
    text_right(dl, fonts::micro, fx, cy + 8.f, u32(col.muted), fbuf);

    const char* stat = driver ? "online" : "offline";
    const ImVec4& sc = driver ? col.green : col.red;
    const float sx = fx - text_width(fonts::micro, fbuf) - 22.f;
    text_right(dl, fonts::micro, sx, cy + 8.f, u32(sc), stat);

    const float dotx = sx - text_width(fonts::micro, stat) - 10.f;
    dl->AddCircleFilled(ImVec2(dotx, cy + 13.f), 3.2f, u32(sc), 12);
    return closed;
}

bool tabs(ImDrawList* dl, const char* id, const char* const* labels, int count,
          int* cur, float x, float y) {
    bool changed = false;
    float cx = x;
    for (int i = 0; i < count; ++i) {
        const char* s = labels[i];
        const float w = text_width(fonts::caption, s);
        char bid[64];
        std::snprintf(bid, sizeof(bid), "%s##%d", id, i);
        bool hov = false;
        if (hit_rect(bid, ImVec2(cx - 2.f, y), ImVec2(cx + w + 8.f, y + 28.f), &hov)) {
            *cur = i;
            changed = true;
        }

        const bool sel = (*cur == i);
        const ImU32 c = u32(sel ? col.text_hi : (hov ? col.text : col.muted));
        text(dl, fonts::caption, cx, y + 6.f, c, s);
        if (sel)
            dl->AddRectFilled(ImVec2(cx, y + 25.f), ImVec2(cx + w, y + 27.f),
                              u32(col.accent), 1.f);
        cx += w + 24.f;
    }
    return changed;
}

bool close_button(ImDrawList* dl, float x, float y) {
    const ImVec2 a(x, y), b(x + 28.f, y + 28.f);
    bool hov = false;
    const bool pressed = hit_rect("##close", a, b, &hov);

    dl->AddRectFilled(a, b, u32(hov ? mix(col.field, col.red, 0.32f) : col.field), 8.f);
    const ImU32 c = u32(hov ? col.text_hi : col.muted);
    dl->AddLine(ImVec2(a.x + 10.f, a.y + 10.f), ImVec2(b.x - 10.f, b.y - 10.f), c, 1.6f);
    dl->AddLine(ImVec2(b.x - 10.f, a.y + 10.f), ImVec2(a.x + 10.f, b.y - 10.f), c, 1.6f);
    return pressed;
}

bool nav_item(ImDrawList* dl, const char* id, const char* glyph, const char* label,
              float x0, float x1, float y, float h, bool selected) {
    bool hov = false;
    const bool pressed = hit_rect(id, ImVec2(x0, y), ImVec2(x1, y + h), &hov);

    const ImGuiID iid = ImGui::GetID(id);
    const float on = anim(iid, selected ? 1.f : 0.f, 16.f);
    const float hv = anim(iid + 1u, (hov && !selected) ? 1.f : 0.f, 18.f);

    if (hv > 0.01f && on < 0.99f)
        dl->AddRectFilled(ImVec2(x0, y), ImVec2(x1, y + h), u32(col.field, 0.60f * hv), 9.f);
    if (on > 0.01f)
        dl->AddRectFilled(ImVec2(x0, y), ImVec2(x1, y + h), u32(col.field, on), 9.f);
    if (on > 0.02f)
        dl->AddRectFilled(ImVec2(x0 + 3.f, y + 12.f), ImVec2(x0 + 6.f, y + h - 12.f),
                          u32(col.accent), 1.5f);

    const ImU32 icon_c = u32(mix(mix(col.muted, col.text, hv), col.accent, on));
    nav_glyph(dl, glyph, x0 + 24.f, y + h * 0.5f, icon_c);

    const ImU32 lbl = u32(mix(mix(col.muted, col.text, hv), col.text_hi, on));
    text(dl, fonts::body, x0 + 44.f, y + h * 0.5f - 9.f, lbl, label);
    return pressed;
}

// ---------------------------------------------------------------------------
// cards
// ---------------------------------------------------------------------------
void card_begin(ImDrawList* dl, const char* id, const char* title,
                float x0, float y0, float x1, float y1) {
    dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), u32(col.card), 12.f);
    dl->AddRect(ImVec2(x0 + 0.5f, y0 + 0.5f), ImVec2(x1 - 0.5f, y1 - 0.5f),
                u32(col.border), 12.f, 0, 1.f);

    if (title && title[0]) {
        text(dl, fonts::caps, x0 + met.row_in, y0 + 16.f, u32(col.text_hi), title);
        dl->AddLine(ImVec2(x0 + met.row_in, y0 + 36.f),
                    ImVec2(x1 - met.row_in, y0 + 36.f), u32(col.divider), 1.f);
    }

    CardState st;
    st.dl = dl;
    st.x0 = x0;
    st.x1 = x1;
    st.y  = y0 + met.card_head;
    st.bottom = y1;
    st.row_x0 = x0 + met.row_in;
    st.row_x1 = x1 - met.row_in;
    st.kv_h = met.row_kv;
    st.id = id;
    g_cards.push_back(st);
    ImGui::PushID(id);
}

void card_end() {
    if (g_cards.empty()) return;
    CardState& c = card();

    if (c.col == 2) {
        const float bot = (c.col_bottom > 0.f) ? c.col_bottom
                                               : std::max(c.col_left_bottom, c.y);
        if (bot > c.col_top + 4.f)
            c.dl->AddLine(ImVec2(c.col_mid, c.col_top + 2.f),
                          ImVec2(c.col_mid, bot - 2.f), u32(col.divider), 1.f);
    }

    ImGui::PopID();
    g_cards.pop_back();
}

void card_section(ImDrawList* dl, const char* label) {
    CardState& c = card();
    const float y = c.y + 8.f;
    c.y += met.section_h;

    dl->AddRectFilled(ImVec2(c.row_x0, y + 3.f), ImVec2(c.row_x0 + 2.f, y + 11.f),
                      u32(col.accent), 1.f);
    text(dl, fonts::caps, c.row_x0 + 10.f, y, u32(col.muted), label);

    const float lx = c.row_x0 + 10.f + text_width(fonts::caps, label) + 10.f;
    if (lx < c.row_x1 - 4.f)
        dl->AddLine(ImVec2(lx, y + 7.f), ImVec2(c.row_x1, y + 7.f), u32(col.divider), 1.f);
}

void card_space(float h) { card().y += h; }

void card_columns(ImDrawList* dl) {
    (void)dl;
    CardState& c = card();
    c.col = 1;
    c.col_top = c.y;
    c.col_mid = (c.x0 + c.x1) * 0.5f;
    c.row_x0 = c.x0 + met.row_in;
    c.row_x1 = c.col_mid - 10.f;
}

void card_next_column(ImDrawList* dl) {
    (void)dl;
    CardState& c = card();
    if (c.col != 1) return;
    c.col_left_bottom = c.y;
    c.col = 2;
    c.y = c.col_top;
    c.row_x0 = c.col_mid + 10.f;
    c.row_x1 = c.x1 - met.row_in;
}

void card_pin(ImDrawList* dl, const char* label, int rows) {
    if (g_cards.empty() || rows <= 0) return;
    CardState& c = card();

    if (c.col == 2 && c.col_bottom <= 0.f)
        c.col_bottom = std::max(c.col_left_bottom, c.y);

    c.row_x0 = c.x0 + met.row_in;
    c.row_x1 = c.x1 - met.row_in;

    // Spread the live rows from just below the content down to the card's
    // bottom edge, so a short page never leaves a hole above the readout.
    const float bottom = c.bottom - met.row_in;
    const float top_min = c.y + 12.f;
    const float header = 26.f;
    float avail = bottom - top_min - header;
    if (avail < (float)rows * met.row_kv) return;

    float h = avail / (float)rows;
    if (h > 54.f) h = 54.f;
    const float top = bottom - (float)rows * h - header;

    dl->AddLine(ImVec2(c.row_x0, top), ImVec2(c.row_x1, top), u32(col.divider), 1.f);
    text(dl, fonts::caps, c.row_x0, top + 8.f, u32(col.faint), label);
    c.kv_h = h;
    c.y = top + header;
}

float card_x0() { return card().x0; }
float card_x1() { return card().x1; }
float card_y()  { return card().y; }
float card_bottom() { return card().bottom; }

// ---------------------------------------------------------------------------
// rows
// ---------------------------------------------------------------------------
bool toggle_row(ImDrawList* dl, const char* label, bool* v,
                float* c1, float* c2, float row_h) {
    const float h = (row_h > 0.f) ? row_h : met.row;
    CardState& c = card();
    const float y = c.y;
    c.y += h;

    const float x0 = c.row_x0;
    const float x1 = c.row_x1;
    const float sw = 42.f, sh = 23.f;
    const float sx = x1 - sw;
    const float sy = y + (h - sh) * 0.5f;

    float slot = sx - 10.f;
    float c1x = 0.f, c2x = 0.f;
    if (c2) { c2x = slot - 18.f; slot -= 24.f; }
    if (c1) { c1x = slot - 18.f; slot -= 24.f; }

    bool hov = false, sw_hov = false;
    bool pressed = hit_rect(label, ImVec2(x0, y), ImVec2(std::max(x0 + 1.f, slot - 2.f), y + h), &hov);
    char sid[96];
    std::snprintf(sid, sizeof(sid), "%s##track", label);
    pressed |= hit_rect(sid, ImVec2(sx - 4.f, sy - 4.f), ImVec2(x1 + 4.f, sy + sh + 4.f), &sw_hov);
    if (pressed) *v = !*v;

    const ImGuiID id = ImGui::GetID(label);
    const float on = anim(id, *v ? 1.f : 0.f, 20.f);
    const float hv = anim(id + 1u, (hov || sw_hov) ? 1.f : 0.f, 18.f);

    row_plate(dl, x0 - 4.f, x1 + 4.f, y, h, hv * 0.9f);

    const ImU32 lc = u32(mix(mix(col.text, col.text_hi, hv * 0.5f), col.text_hi, on * 0.5f));
    text(dl, fonts::body, x0, y + h * 0.5f - 9.f, lc, label);

    ImGui::PushID(label);
    if (c2) swatch(dl, "##c2", c2x, y + h * 0.5f - 10.f, c2);
    if (c1) swatch(dl, "##c1", c1x, y + h * 0.5f - 10.f, c1);
    ImGui::PopID();

    const ImVec2 ta(sx, sy), tb(x1, sy + sh);
    dl->AddRectFilled(ta, tb, u32(mix(col.field_hot, col.accent, on)), sh * 0.5f);
    if (on < 0.99f)
        dl->AddRect(ta, tb, u32(alpha(col.border, 1.f - on * 0.8f)), sh * 0.5f, 0, 1.f);
    const float kx = ta.x + sh * 0.5f + on * (sw - sh);
    dl->AddCircleFilled(ImVec2(kx, (ta.y + tb.y) * 0.5f), sh * 0.5f - 3.f,
                        u32(mix(col.muted, col.window, on)), 24);
    return pressed;
}

bool slider_row(ImDrawList* dl, const char* label, float* v, float lo, float hi, const char* fmt) {
    const float h = met.row_slide;
    CardState& c = card();
    const float y = c.y;
    c.y += h;

    const float x0 = c.row_x0;
    const float x1 = c.row_x1;
    if (x1 - x0 < 40.f) return false;

    char buf[48];
    std::snprintf(buf, sizeof(buf), fmt, *v);

    bool hov = false, held = false;
    hit_rect(label, ImVec2(x0, y), ImVec2(x1, y + h), &hov, &held);

    const ImGuiID id = ImGui::GetID(label);
    const float hv = anim(id + 1u, hov ? 1.f : 0.f, 18.f);
    row_plate(dl, x0 - 4.f, x1 + 4.f, y, h, hv * 0.9f);

    text(dl, fonts::caption, x0, y + 9.f, u32(col.text), label);
    text_right(dl, fonts::caption, x1, y + 9.f, u32(col.text_hi), buf);

    const float ty = y + 32.f;
    float t = (hi > lo) ? (*v - lo) / (hi - lo) : 0.f;
    t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);

    if (held && ImGui::IsMousePosValid()) {
        const float nt = (ImGui::GetIO().MousePos.x - origin.x - x0) / std::max(1.f, x1 - x0);
        t = nt < 0.f ? 0.f : (nt > 1.f ? 1.f : nt);
        *v = lo + t * (hi - lo);
    }

    const float fill = anim(id, t, 24.f);
    const float fx = x0 + (x1 - x0) * fill;

    dl->AddRectFilled(ImVec2(x0, ty), ImVec2(x1, ty + 5.f), u32(col.border), 3.f);
    if (fx > x0 + 0.5f)
        dl->AddRectFilled(ImVec2(x0, ty), ImVec2(fx, ty + 5.f), u32(col.accent), 3.f);

    dl->AddCircleFilled(ImVec2(fx, ty + 2.5f), 6.f, u32(col.text_hi), 24);
    dl->AddCircle(ImVec2(fx, ty + 2.5f), 6.f, u32(alpha(col.accent, 0.30f + hv * 0.45f)), 24, 1.4f);
    return held;
}

bool combo_row(ImDrawList* dl, const char* label, int* cur, const char* const* items, int count) {
    const float h = met.row_combo;
    CardState& c = card();
    const float y = c.y;
    c.y += h;

    const float x0 = c.row_x0;
    const float x1 = c.row_x1;
    const float bw = std::min(140.f, std::max(64.f, (x1 - x0) * 0.48f));
    const ImVec2 a(x1 - bw, y + 5.f), b(x1, y + h - 5.f);

    bool hov = false;
    const bool clicked = hit_rect(label, ImVec2(x0, y), ImVec2(x1, y + h), &hov);

    ImGui::PushID(label);
    const bool open = ImGui::IsPopupOpen("##dd");
    const ImGuiID iid = ImGui::GetID(label);
    const float hv = anim(iid, (hov || open) ? 1.f : 0.f, 20.f);
    row_plate(dl, x0 - 4.f, x1 + 4.f, y, h, hv * 0.9f);

    text(dl, fonts::body, x0, y + h * 0.5f - 9.f, u32(col.text), label);

    if (clicked) ImGui::OpenPopup("##dd");

    dl->AddRectFilled(a, b, u32(mix(col.field, col.field_hot, hv)), 7.f);
    dl->AddRect(a, b, u32(mix(col.border, col.accent, hv * 0.7f)), 7.f, 0, 1.f);

    const int sel = (count > 0) ? std::max(0, std::min(count - 1, *cur)) : 0;
    const char* shown = (count > 0) ? items[sel] : "--";
    text(dl, fonts::caption, a.x + 12.f, y + h * 0.5f - 8.f, u32(col.text_hi), shown);

    const float ax = b.x - 16.f, ay = (a.y + b.y) * 0.5f;
    const ImU32 ch = u32(hv > 0.5f ? col.accent : col.muted);
    dl->AddLine(ImVec2(ax - 4.f, ay - 2.f), ImVec2(ax, ay + 2.5f), ch, 1.5f);
    dl->AddLine(ImVec2(ax, ay + 2.5f), ImVec2(ax + 4.f, ay - 2.f), ch, 1.5f);

    bool changed = false;
    push_popup_style();
    ImGui::SetNextWindowPos(ImVec2(a.x + origin.x, b.y + 5.f + origin.y));
    ImGui::SetNextWindowSize(ImVec2(bw + 30.f, 0.f));
    if (ImGui::BeginPopup("##dd", ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                                  ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar)) {
        const float w = bw + 18.f;
        for (int i = 0; i < count; ++i) {
            ImGui::PushID(i);
            if (ImGui::Selectable(items[i], i == sel, 0, ImVec2(w, 25.f))) {
                *cur = i;
                changed = true;
                ImGui::CloseCurrentPopup();
            }
            if (i == sel) {
                const ImVec2 rmin = ImGui::GetItemRectMin();
                const ImVec2 rmax = ImGui::GetItemRectMax();
                ImGui::GetWindowDrawList()->AddRectFilled(
                    ImVec2(rmin.x + 4.f, rmin.y + 6.f), ImVec2(rmin.x + 6.f, rmax.y - 6.f),
                    u32(col.accent), 1.f);
            }
            ImGui::PopID();
        }
        ImGui::EndPopup();
    }
    pop_popup_style();
    ImGui::PopID();
    return changed;
}

bool button_row(ImDrawList* dl, const char* id, const char* label, bool danger) {
    const float h = 46.f;
    CardState& c = card();
    const float y = c.y;
    c.y += h;

    const float x0 = c.row_x0;
    const float x1 = c.row_x1;
    const ImVec2 a(x0, y + 4.f), b(x1, y + h - 4.f);

    bool hov = false;
    const bool pressed = hit_rect(id, a, b, &hov);
    const float hv = anim(ImGui::GetID(id), hov ? 1.f : 0.f, 20.f);

    if (danger) {
        dl->AddRectFilled(a, b, u32(mix(col.card, col.red, 0.12f + hv * 0.12f)), met.row_r);
        dl->AddRect(a, b, u32(mix(col.border, col.red, 0.35f + hv * 0.45f)), met.row_r, 0, 1.f);
        text_center(dl, fonts::caps, (a.x + b.x) * 0.5f, y + 16.f,
                    u32(mix(col.text, col.text_hi, hv)), label);
    } else {
        dl->AddRectFilled(a, b, u32(mix(col.accent, col.accent_hi, hv * 0.5f)), met.row_r);
        text_center(dl, fonts::caps, (a.x + b.x) * 0.5f, y + 16.f, u32(col.window), label);
    }
    return pressed;
}

void kv_row(ImDrawList* dl, const char* key, const char* value, const ImVec4& value_col) {
    const float h = card().kv_h;
    CardState& c = card();
    const float y = c.y;
    c.y += h;

    text(dl, fonts::caption, c.row_x0, y + h * 0.5f - 7.f, u32(col.muted), key);
    text_right(dl, fonts::caption, c.row_x1, y + h * 0.5f - 7.f, u32(value_col), value);
}

void colour_row(ImDrawList* dl, const char* label, float* rgba) {
    const float h = met.row;
    CardState& c = card();
    const float y = c.y;
    c.y += h;

    text(dl, fonts::body, c.row_x0, y + h * 0.5f - 9.f, u32(col.text), label);
    swatch(dl, label, c.row_x1 - 20.f, y + h * 0.5f - 10.f, rgba);
}

void note_row(ImDrawList* dl, const char* s, const ImVec4& c) {
    const float h = met.row_note;
    CardState& c2 = card();
    const float y = c2.y;
    c2.y += h;
    text(dl, fonts::micro, c2.row_x0, y + 2.f, u32(c), s);
}

void swatch(ImDrawList* dl, const char* id, float x, float y, float* rgba) {
    const ImVec2 a(x, y), b(x + 20.f, y + 20.f);
    bool hov = false;
    const bool pressed = hit_rect(id, a, b, &hov);

    ImGui::PushID(id);
    if (pressed) ImGui::OpenPopup("##pick");

    dl->AddRectFilled(a, b, u32(ImVec4(rgba[0], rgba[1], rgba[2], 1.f)), 6.f);
    dl->AddRect(a, b, u32(hov ? col.text_hi : col.border), 6.f, 0, 1.f);

    push_popup_style();
    ImGui::SetNextWindowPos(ImVec2(a.x + origin.x, b.y + 5.f + origin.y));
    ImGui::SetNextWindowSize(ImVec2(222.f, 0.f));
    if (ImGui::BeginPopup("##pick", ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                                    ImGuiWindowFlags_NoTitleBar)) {
        ImGui::PushItemWidth(206.f);
        ImGui::ColorPicker3("##rgb", rgba,
                            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_PickerHueBar |
                            ImGuiColorEditFlags_NoSidePreview);
        ImGui::PopItemWidth();
        ImGui::EndPopup();
    }
    pop_popup_style();
    ImGui::PopID();
}

} // namespace rui
