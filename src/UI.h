#pragma once

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <string>
#include <sstream>
#include <iomanip>
#include <functional>
#include <vector>
#include <algorithm>
#include <cmath>

/**
 * @brief Simple immediate-mode UI system for the ray tracer
 * 
 * Provides text inputs, sliders, and buttons for parameter editing.
 */

// Forward declarations
struct UIContext;

// ========== UTILITY FUNCTIONS ==========

inline void draw_rect(SDL_Surface* surface, int x, int y, int w, int h, SDL_Color color) {
    SDL_Rect rect = {x, y, w, h};
    Uint32 pixel = SDL_MapRGB(surface->format, color.r, color.g, color.b);
    SDL_FillRect(surface, &rect, pixel);
}

inline void draw_rect_outline(SDL_Surface* surface, int x, int y, int w, int h, SDL_Color color, int thickness = 1) {
    Uint32 pixel = SDL_MapRGB(surface->format, color.r, color.g, color.b);
    // Top
    SDL_Rect top = {x, y, w, thickness};
    SDL_FillRect(surface, &top, pixel);
    // Bottom
    SDL_Rect bottom = {x, y + h - thickness, w, thickness};
    SDL_FillRect(surface, &bottom, pixel);
    // Left
    SDL_Rect left = {x, y, thickness, h};
    SDL_FillRect(surface, &left, pixel);
    // Right
    SDL_Rect right = {x + w - thickness, y, thickness, h};
    SDL_FillRect(surface, &right, pixel);
}

inline void draw_text(SDL_Surface* surface, TTF_Font* font, const std::string& text, 
                      int x, int y, SDL_Color color) {
    if (!font || text.empty()) return;
    SDL_Surface* text_surface = TTF_RenderText_Blended(font, text.c_str(), color);
    if (text_surface) {
        SDL_Rect dest = {x, y, text_surface->w, text_surface->h};
        SDL_BlitSurface(text_surface, nullptr, surface, &dest);
        SDL_FreeSurface(text_surface);
    }
}

inline bool point_in_rect(int px, int py, int rx, int ry, int rw, int rh) {
    return px >= rx && px < rx + rw && py >= ry && py < ry + rh;
}

// ========== UI COLORS ==========

struct UIColors {
    SDL_Color background = {40, 40, 45, 255};
    SDL_Color panel = {50, 50, 55, 255};
    SDL_Color text = {220, 220, 220, 255};
    SDL_Color text_dim = {150, 150, 150, 255};
    SDL_Color accent = {100, 150, 250, 255};
    SDL_Color button = {60, 60, 70, 255};
    SDL_Color button_hover = {80, 80, 100, 255};
    SDL_Color button_active = {100, 100, 130, 255};
    SDL_Color input_bg = {30, 30, 35, 255};
    SDL_Color input_border = {80, 80, 90, 255};
    SDL_Color input_focus = {100, 150, 250, 255};
    SDL_Color slider_track = {60, 60, 70, 255};
    SDL_Color slider_fill = {100, 150, 250, 255};
    SDL_Color slider_thumb = {200, 200, 210, 255};
    SDL_Color section_header = {70, 130, 200, 255};
};

// ========== UI CONTEXT ==========

struct UIContext {
    SDL_Surface* surface = nullptr;
    TTF_Font* font = nullptr;
    TTF_Font* font_small = nullptr;
    UIColors colors;
    
    int mouse_x = 0;
    int mouse_y = 0;
    bool mouse_down = false;
    bool mouse_clicked = false;
    bool mouse_released = false;
    
    // Text input state
    int active_input_id = -1;
    std::string input_buffer;
    int cursor_pos = 0;
    
    // Slider drag state
    int dragging_slider_id = -1;
    
    // Current layout position
    int layout_x = 0;
    int layout_y = 0;
    int panel_width = 300;
    int padding = 8;
    int line_height = 22;
    
    // ID generation
    int next_id = 0;
    
    void reset_frame() {
        next_id = 0;
        mouse_clicked = false;
        mouse_released = false;
    }
    
    int get_id() { return next_id++; }
    
    void advance_line(int height = 0) {
        layout_y += (height > 0 ? height : line_height);
    }
};

// ========== UI COMPONENTS ==========

// Section header with colored text
inline void ui_section(UIContext& ctx, const std::string& title) {
    draw_text(ctx.surface, ctx.font, title, ctx.layout_x, ctx.layout_y, ctx.colors.section_header);
    ctx.advance_line(24);
}

// Label - just text
inline void ui_label(UIContext& ctx, const std::string& text, SDL_Color color = {0, 0, 0, 0}) {
    if (color.a == 0) color = ctx.colors.text;
    draw_text(ctx.surface, ctx.font_small, text, ctx.layout_x, ctx.layout_y, color);
    ctx.advance_line();
}

// Value display - label: value
inline void ui_value(UIContext& ctx, const std::string& label, const std::string& value) {
    std::string text = label + ": " + value;
    draw_text(ctx.surface, ctx.font_small, text, ctx.layout_x, ctx.layout_y, ctx.colors.text_dim);
    ctx.advance_line();
}

// Button - returns true if clicked
inline bool ui_button(UIContext& ctx, const std::string& label, int width = 0) {
    int id = ctx.get_id();
    if (width <= 0) width = ctx.panel_width - 2 * ctx.padding;
    int height = 28;
    int x = ctx.layout_x;
    int y = ctx.layout_y;
    
    bool hovered = point_in_rect(ctx.mouse_x, ctx.mouse_y, x, y, width, height);
    bool clicked = hovered && ctx.mouse_clicked;
    
    SDL_Color bg = hovered ? (ctx.mouse_down ? ctx.colors.button_active : ctx.colors.button_hover)
                           : ctx.colors.button;
    
    draw_rect(ctx.surface, x, y, width, height, bg);
    draw_rect_outline(ctx.surface, x, y, width, height, ctx.colors.input_border);
    
    // Center text
    int text_w = 0, text_h = 0;
    TTF_SizeText(ctx.font_small, label.c_str(), &text_w, &text_h);
    draw_text(ctx.surface, ctx.font_small, label,
              x + (width - text_w) / 2, y + (height - text_h) / 2, ctx.colors.text);
    
    ctx.advance_line(height + 4);
    return clicked;
}

// Text input - editable string, returns true if value changed
inline bool ui_text_input(UIContext& ctx, const std::string& label, std::string& value, int width = 0) {
    int id = ctx.get_id();
    if (width <= 0) width = ctx.panel_width - 2 * ctx.padding;
    int input_width = width - 100;
    int height = 24;
    int x = ctx.layout_x;
    int y = ctx.layout_y;
    int input_x = x + 100;
    
    // Draw label
    draw_text(ctx.surface, ctx.font_small, label, x, y + 3, ctx.colors.text);
    
    // Check if clicked
    bool hovered = point_in_rect(ctx.mouse_x, ctx.mouse_y, input_x, y, input_width, height);
    if (hovered && ctx.mouse_clicked) {
        ctx.active_input_id = id;
        ctx.input_buffer = value;
        ctx.cursor_pos = static_cast<int>(value.length());
    }
    
    bool is_active = (ctx.active_input_id == id);
    
    // Draw input box
    draw_rect(ctx.surface, input_x, y, input_width, height, ctx.colors.input_bg);
    draw_rect_outline(ctx.surface, input_x, y, input_width, height, 
                      is_active ? ctx.colors.input_focus : ctx.colors.input_border);
    
    // Draw text
    std::string display_text = is_active ? ctx.input_buffer : value;
    draw_text(ctx.surface, ctx.font_small, display_text, input_x + 5, y + 3, ctx.colors.text);
    
    // Draw cursor
    if (is_active) {
        int cursor_x = input_x + 5;
        if (ctx.cursor_pos > 0) {
            std::string sub = ctx.input_buffer.substr(0, ctx.cursor_pos);
            int tw, th;
            TTF_SizeText(ctx.font_small, sub.c_str(), &tw, &th);
            cursor_x += tw;
        }
        // Blinking cursor (simple version - always on)
        draw_rect(ctx.surface, cursor_x, y + 4, 1, height - 8, ctx.colors.text);
    }
    
    ctx.advance_line(height + 5);
    
    // Return true if enter was pressed and value changed
    if (is_active && value != ctx.input_buffer) {
        return true;  // Caller should check for Enter key
    }
    return false;
}

// Integer input with +/- buttons
inline bool ui_int_input(UIContext& ctx, const std::string& label, int& value, int min_val, int max_val, int step = 1) {
    int id = ctx.get_id();
    int width = ctx.panel_width - 2 * ctx.padding;
    int height = 24;
    int x = ctx.layout_x;
    int y = ctx.layout_y;
    int btn_w = 24;
    int input_w = 60;
    int input_x = x + width - input_w - btn_w * 2 - 10;
    
    bool changed = false;
    
    // Draw label
    draw_text(ctx.surface, ctx.font_small, label, x, y + 3, ctx.colors.text);
    
    // Minus button
    int minus_x = input_x - btn_w - 5;
    bool minus_hover = point_in_rect(ctx.mouse_x, ctx.mouse_y, minus_x, y, btn_w, height);
    draw_rect(ctx.surface, minus_x, y, btn_w, height, 
              minus_hover ? ctx.colors.button_hover : ctx.colors.button);
    draw_text(ctx.surface, ctx.font_small, "-", minus_x + 8, y + 3, ctx.colors.text);
    if (minus_hover && ctx.mouse_clicked && value > min_val) {
        value = std::max(min_val, value - step);
        changed = true;
    }
    
    // Value display
    draw_rect(ctx.surface, input_x, y, input_w, height, ctx.colors.input_bg);
    draw_rect_outline(ctx.surface, input_x, y, input_w, height, ctx.colors.input_border);
    std::string val_str = std::to_string(value);
    int tw, th;
    TTF_SizeText(ctx.font_small, val_str.c_str(), &tw, &th);
    draw_text(ctx.surface, ctx.font_small, val_str, 
              input_x + (input_w - tw) / 2, y + 3, ctx.colors.text);
    
    // Plus button
    int plus_x = input_x + input_w + 5;
    bool plus_hover = point_in_rect(ctx.mouse_x, ctx.mouse_y, plus_x, y, btn_w, height);
    draw_rect(ctx.surface, plus_x, y, btn_w, height,
              plus_hover ? ctx.colors.button_hover : ctx.colors.button);
    draw_text(ctx.surface, ctx.font_small, "+", plus_x + 7, y + 3, ctx.colors.text);
    if (plus_hover && ctx.mouse_clicked && value < max_val) {
        value = std::min(max_val, value + step);
        changed = true;
    }
    
    ctx.advance_line(height + 3);
    return changed;
}

// Float slider with text input
inline bool ui_slider(UIContext& ctx, const std::string& label, float& value, 
                      float min_val, float max_val, int decimals = 2) {
    int id = ctx.get_id();
    int width = ctx.panel_width - 2 * ctx.padding;
    int height = 20;
    int x = ctx.layout_x;
    int y = ctx.layout_y;
    int slider_w = width - 140;
    int slider_x = x + 80;
    int value_x = slider_x + slider_w + 10;
    
    bool changed = false;
    
    // Draw label
    draw_text(ctx.surface, ctx.font_small, label, x, y + 2, ctx.colors.text);
    
    // Slider track
    int track_y = y + height / 2 - 3;
    draw_rect(ctx.surface, slider_x, track_y, slider_w, 6, ctx.colors.slider_track);
    
    // Slider fill
    float t = (value - min_val) / (max_val - min_val);
    t = std::max(0.0f, std::min(1.0f, t));
    int fill_w = static_cast<int>(t * slider_w);
    draw_rect(ctx.surface, slider_x, track_y, fill_w, 6, ctx.colors.slider_fill);
    
    // Slider thumb
    int thumb_x = slider_x + fill_w - 6;
    int thumb_y = y + height / 2 - 8;
    bool thumb_hover = point_in_rect(ctx.mouse_x, ctx.mouse_y, slider_x - 5, track_y - 5, slider_w + 10, 16);
    
    draw_rect(ctx.surface, thumb_x, thumb_y, 12, 16, 
              thumb_hover ? ctx.colors.accent : ctx.colors.slider_thumb);
    
    // Handle dragging
    if (thumb_hover && ctx.mouse_clicked) {
        ctx.dragging_slider_id = id;
    }
    if (ctx.dragging_slider_id == id) {
        if (ctx.mouse_down) {
            float new_t = static_cast<float>(ctx.mouse_x - slider_x) / slider_w;
            new_t = std::max(0.0f, std::min(1.0f, new_t));
            float new_val = min_val + new_t * (max_val - min_val);
            if (new_val != value) {
                value = new_val;
                changed = true;
            }
        } else {
            ctx.dragging_slider_id = -1;
        }
    }
    
    // Value display
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(decimals) << value;
    draw_text(ctx.surface, ctx.font_small, ss.str(), value_x, y + 2, ctx.colors.text_dim);
    
    ctx.advance_line(height + 4);
    return changed;
}

// Vec3 input (3 float sliders)
inline bool ui_vec3_input(UIContext& ctx, const std::string& label, 
                          float& x_val, float& y_val, float& z_val,
                          float min_val, float max_val) {
    bool changed = false;
    
    draw_text(ctx.surface, ctx.font_small, label, ctx.layout_x, ctx.layout_y, ctx.colors.text);
    ctx.advance_line(20);
    
    int orig_x = ctx.layout_x;
    ctx.layout_x += 15;  // Indent
    
    if (ui_slider(ctx, "X", x_val, min_val, max_val)) changed = true;
    if (ui_slider(ctx, "Y", y_val, min_val, max_val)) changed = true;
    if (ui_slider(ctx, "Z", z_val, min_val, max_val)) changed = true;
    
    ctx.layout_x = orig_x;
    return changed;
}

// Scene selector with prev/next buttons and direct input
// Static state for scene input editing
static int scene_selector_editing_id = -1;
static std::string scene_selector_input_buffer;

inline bool ui_scene_selector(UIContext& ctx, const std::string& label, int& scene_num,
                               int max_scenes, const std::string& scene_name) {
    int id = ctx.get_id();
    int width = ctx.panel_width - 2 * ctx.padding;
    int height = 28;
    int x = ctx.layout_x;
    int y = ctx.layout_y;
    int btn_w = 30;
    
    bool changed = false;
    bool is_editing = (scene_selector_editing_id == id);
    
    // Draw label
    draw_text(ctx.surface, ctx.font_small, label, x, y + 5, ctx.colors.text);
    
    // Prev button
    int prev_x = x + 60;
    bool prev_hover = point_in_rect(ctx.mouse_x, ctx.mouse_y, prev_x, y, btn_w, height);
    draw_rect(ctx.surface, prev_x, y, btn_w, height,
              prev_hover ? ctx.colors.button_hover : ctx.colors.button);
    draw_text(ctx.surface, ctx.font_small, "<", prev_x + 10, y + 5, ctx.colors.text);
    if (prev_hover && ctx.mouse_clicked && !is_editing) {
        scene_num--;
        if (scene_num < 1) scene_num = max_scenes;
        changed = true;
    }
    
    // Scene number (clickable for direct input)
    int num_x = prev_x + btn_w + 5;
    int num_w = 60;
    bool num_hover = point_in_rect(ctx.mouse_x, ctx.mouse_y, num_x, y, num_w, height);
    
    // Handle click to start editing
    if (num_hover && ctx.mouse_clicked && !is_editing) {
        scene_selector_editing_id = id;
        scene_selector_input_buffer = "";  // Start with empty buffer for clean input
        is_editing = true;
    }
    
    // Draw the input box
    draw_rect(ctx.surface, num_x, y, num_w, height, ctx.colors.input_bg);
    draw_rect_outline(ctx.surface, num_x, y, num_w, height,
                      is_editing ? ctx.colors.input_focus : (num_hover ? ctx.colors.accent : ctx.colors.input_border));
    
    if (is_editing) {
        // Show the input buffer with cursor
        std::string display = scene_selector_input_buffer + "_";
        int tw, th;
        TTF_SizeText(ctx.font_small, display.c_str(), &tw, &th);
        draw_text(ctx.surface, ctx.font_small, display,
                  num_x + (num_w - tw) / 2, y + 5, ctx.colors.text);
    } else {
        // Show scene number
        std::string num_str = std::to_string(scene_num) + "/" + std::to_string(max_scenes);
        int tw, th;
        TTF_SizeText(ctx.font_small, num_str.c_str(), &tw, &th);
        draw_text(ctx.surface, ctx.font_small, num_str,
                  num_x + (num_w - tw) / 2, y + 5, ctx.colors.text);
    }
    
    // Next button
    int next_x = num_x + num_w + 5;
    bool next_hover = point_in_rect(ctx.mouse_x, ctx.mouse_y, next_x, y, btn_w, height);
    draw_rect(ctx.surface, next_x, y, btn_w, height,
              next_hover ? ctx.colors.button_hover : ctx.colors.button);
    draw_text(ctx.surface, ctx.font_small, ">", next_x + 10, y + 5, ctx.colors.text);
    if (next_hover && ctx.mouse_clicked && !is_editing) {
        scene_num++;
        if (scene_num > max_scenes) scene_num = 1;
        changed = true;
    }
    
    ctx.advance_line(height + 2);
    
    // Scene name
    draw_text(ctx.surface, ctx.font_small, scene_name, x + 15, ctx.layout_y, ctx.colors.text_dim);
    ctx.advance_line(18);
    
    return changed;
}

// Call this from event handler to process keyboard input for scene selector
inline bool ui_scene_selector_handle_key(int& scene_num, int max_scenes, SDL_Keycode key, char typed_char) {
    if (scene_selector_editing_id < 0) return false;
    
    bool changed = false;
    
    if (key == SDLK_ESCAPE) {
        // Cancel editing
        scene_selector_editing_id = -1;
        scene_selector_input_buffer.clear();
    } else if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
        // Apply the input
        if (!scene_selector_input_buffer.empty()) {
            int new_scene = std::atoi(scene_selector_input_buffer.c_str());
            if (new_scene >= 1 && new_scene <= max_scenes) {
                scene_num = new_scene;
                changed = true;
            }
        }
        scene_selector_editing_id = -1;
        scene_selector_input_buffer.clear();
    } else if (key == SDLK_BACKSPACE) {
        if (!scene_selector_input_buffer.empty()) {
            scene_selector_input_buffer.pop_back();
        }
    } else if (typed_char >= '0' && typed_char <= '9') {
        // Only allow up to 3 digits
        if (scene_selector_input_buffer.length() < 3) {
            scene_selector_input_buffer += typed_char;
        }
    }
    
    return changed;
}

// Check if scene selector is currently in edit mode
inline bool ui_scene_selector_is_editing() {
    return scene_selector_editing_id >= 0;
}

// Cancel any active scene selector editing
inline void ui_scene_selector_cancel_edit() {
    scene_selector_editing_id = -1;
    scene_selector_input_buffer.clear();
}

// Spacer
inline void ui_spacer(UIContext& ctx, int height = 10) {
    ctx.layout_y += height;
}

// Horizontal line
inline void ui_separator(UIContext& ctx) {
    int width = ctx.panel_width - 2 * ctx.padding;
    draw_rect(ctx.surface, ctx.layout_x, ctx.layout_y + 4, width, 1, ctx.colors.input_border);
    ctx.advance_line(12);
}
