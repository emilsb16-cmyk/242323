// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

// ROB RUN // menu widget layer.
#pragma once

#include "imgui.h"
#include "theme.hpp"

namespace rui {

// text
void text(ImDrawList* dl, ImFont* font, float x, float y, ImU32 c, const char* s);
void text_right(ImDrawList* dl, ImFont* font, float right, float y, ImU32 c, const char* s);
void text_center(ImDrawList* dl, ImFont* font, float cx, float y, ImU32 c, const char* s);
ImVec2 text_size(ImFont* font, const char* s);
float  text_width(ImFont* font, const char* s);

// chrome
void shell(ImDrawList* dl);
void brand(ImDrawList* dl);
bool header(ImDrawList* dl, const char* title, bool driver, float fps);
bool nav_item(ImDrawList* dl, const char* id, const char* glyph, const char* label,
              float x0, float x1, float y, float h, bool selected);
bool tabs(ImDrawList* dl, const char* id, const char* const* labels, int count,
          int* cur, float x, float y);
bool close_button(ImDrawList* dl, float x, float y);

// cards
void card_begin(ImDrawList* dl, const char* id, const char* title,
                float x0, float y0, float x1, float y1);
void card_end();
void card_section(ImDrawList* dl, const char* label);
void card_space(float h);
// Split the remaining card body into two equal columns.  Call before any row,
// then card_next_column() to jump to the right one.
void card_columns(ImDrawList* dl);
void card_next_column(ImDrawList* dl);
// Anchor a block of `rows` key/value rows to the bottom edge of the card, under
// a small label and hairline.  Content above is never moved.
void card_pin(ImDrawList* dl, const char* label, int rows);
float card_x0();
float card_x1();
float card_y();
float card_bottom();

// rows
bool toggle_row(ImDrawList* dl, const char* label, bool* v,
                float* c1 = nullptr, float* c2 = nullptr, float row_h = 0.f);
bool slider_row(ImDrawList* dl, const char* label, float* v, float lo, float hi, const char* fmt);
bool combo_row(ImDrawList* dl, const char* label, int* cur, const char* const* items, int count);
bool button_row(ImDrawList* dl, const char* id, const char* label, bool danger = false);
void kv_row(ImDrawList* dl, const char* key, const char* value, const ImVec4& value_col);
void colour_row(ImDrawList* dl, const char* label, float* rgba);
void note_row(ImDrawList* dl, const char* s, const ImVec4& c = col.faint);
void swatch(ImDrawList* dl, const char* id, float x, float y, float* rgba);

} // namespace rui
