#pragma once
// Small helpers shared by the lambdas in layouts/.

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>

#include "esphome/components/lvgl/lvgl_esphome.h"

namespace ui {

// LVGL redraws a label even when it is set to the text it already shows, and
// Home Assistant repeats values often, so compare first.
inline void text(lv_obj_t *label, const char *value) {
  if (strcmp(lv_label_get_text(label), value) != 0)
    lv_label_set_text(label, value);
}

inline void textf(lv_obj_t *label, const char *format, ...) {
  char buf[48];
  va_list args;
  va_start(args, format);
  vsnprintf(buf, sizeof(buf), format, args);
  va_end(args);
  text(label, buf);
}

// A sensor reading, or "--" while it is unknown.
inline void number(lv_obj_t *label, const char *format, float value) {
  if (std::isnan(value)) {
    text(label, "--");
  } else {
    textf(label, format, value);
  }
}

inline void text_color(lv_obj_t *obj, uint32_t color) {
  lv_obj_set_style_text_color(obj, lv_color_hex(color), LV_PART_MAIN);
}

inline void bg_color(lv_obj_t *obj, uint32_t color, lv_style_selector_t selector = LV_PART_MAIN) {
  lv_obj_set_style_bg_color(obj, lv_color_hex(color), selector);
}

inline void checked(lv_obj_t *obj, bool on) {
  if (lv_obj_has_state(obj, LV_STATE_CHECKED) == on)
    return;
  if (on) {
    lv_obj_add_state(obj, LV_STATE_CHECKED);
  } else {
    lv_obj_remove_state(obj, LV_STATE_CHECKED);
  }
}

inline void visible(lv_obj_t *obj, bool show) {
  if (show) {
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
  }
}

// True from hour `from` up to, not including, `until`; may span midnight.
inline bool within_hours(int hour, int from, int until) {
  return from <= until ? hour >= from && hour < until : hour >= from || hour < until;
}

// --- Climate -------------------------------------------------------------

struct Tones {
  uint32_t off, cool, heat, automatic, other;
};

inline uint32_t tone(const std::string &mode, const Tones &tones) {
  if (mode == "cool")
    return tones.cool;
  if (mode == "heat")
    return tones.heat;
  if (mode == "auto" || mode == "heat_cool")
    return tones.automatic;
  if (mode == "fan_only" || mode == "dry")
    return tones.other;
  return tones.off;
}

// `action` is hvac_action where the device reports one, else empty.
inline const char *mode_label(const std::string &mode, const std::string &action) {
  if (mode == "off")
    return "Off";
  if (action == "idle")
    return "Idle";
  if (mode == "heat")
    return "Heating";
  if (mode == "cool")
    return "Cooling";
  if (mode == "auto" || mode == "heat_cool")
    return "Auto";
  if (mode == "fan_only")
    return "Fan only";
  if (mode == "dry")
    return "Drying";
  return mode.empty() ? "--" : mode.c_str();
}

// --- Lamps ---------------------------------------------------------------

// The lamp's hue, lightened so that dark text stays readable on it.
inline uint32_t lamp_color(int hue, int saturation) {
  const float s = saturation / 100.0f;
  const float l = 1.0f - 0.35f * s;
  const float c = (1.0f - std::fabs(2.0f * l - 1.0f)) * s;
  const float h = (hue % 360) / 60.0f;
  const float x = c * (1.0f - std::fabs(std::fmod(h, 2.0f) - 1.0f));
  const float m = l - c / 2.0f;
  float r = 0, g = 0, b = 0;
  switch ((int) h) {
    case 0: r = c; g = x; break;
    case 1: r = x; g = c; break;
    case 2: g = c; b = x; break;
    case 3: g = x; b = c; break;
    case 4: r = x; b = c; break;
    default: r = c; b = x; break;
  }
  auto channel = [m](float v) { return (uint32_t) std::lround((v + m) * 255.0f); };
  return (channel(r) << 16) | (channel(g) << 8) | channel(b);
}

// Home Assistant's hs_color: "(30.0, 100.0)" or "[30.0, 100.0]". Leaves the
// outputs alone when the lamp reports none, which is the case while it is off.
inline bool parse_hs(const std::string &value, int &hue, int &saturation) {
  float h, s;
  if (sscanf(value.c_str(), "%*[[(]%f , %f", &h, &s) != 2)
    return false;
  hue = (int) h;
  saturation = (int) s;
  return true;
}

}  // namespace ui
