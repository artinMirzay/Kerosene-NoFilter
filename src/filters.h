// Port of keiranross/nofilter's nofilter.luau, 2026-12-17. GPL-3.0.
// Percentages in the menu mean how much of the game's effect to keep.
#pragma once
#include <cmath>
#include <cstdint>

namespace nf {
enum Group { Vignette, Colour, Grain, Lens, Heat, Groups };

struct Filter { const char* setting; const char* label; const char* description; };
constexpr Filter filters[Groups] = {
    {"vignette", "Vignette", "Dark edges and the screen gradient. Keep 0% for clear edges."},
    {"colour_filter", "Colour Filter", "Keep 0% to neutralize the game's warm yellow-green tint."},
    {"film_grain", "Film Grain", "Noise added by some screen effects. Keep 100% for the original."},
    {"lens_effects", "Lens Effects", "Colour fringes near the edges and lens distortion."},
    {"heat_haze", "Heat Haze", "Shimmer from all four heat layers above hot surfaces."}
};

struct Settings {
    float keep[Groups] = {0, 0, 1, 1, 1};
    char key[17] = "U";
    bool original() const {
        for (float v : keep) if (v < 1) return false;
        return true;
    }
};

struct Variable { Group group; const char* name; float neutral; };
constexpr Variable variables[] = {
    {Vignette, "postfx_vignette_intensity", 0},
    {Vignette, "postfx_grad_top_col_mult", 1},
    {Vignette, "postfx_grad_middle_col_mult", 1},
    {Vignette, "postfx_grad_bottom_col_mult", 1},
    {Vignette, "postfx_grad_top_dynamic_mult", 0},
    {Vignette, "postfx_grad_middle_dynamic_mult", 0},
    {Vignette, "postfx_grad_bot_dynamic_mult", 0},
    {Vignette, "postfx_grad_left_dynamic_mult", 0},
    {Vignette, "postfx_grad_center_dynamic_mult", 0},
    {Vignette, "postfx_grad_right_dynamic_mult", 0},
    {Vignette, "postfx_grad_dynamic_contrast_heuristic_enable", 0},
    {Colour, "color_temperature_target", 0},
    {Colour, "color_temperature_tint", 0},
    {Grain, "postfx_noise", 0},
    {Lens, "chrom_aberration_coeff", 0},
    {Lens, "chrom_aberration_coeff2", 0},
    {Lens, "lens_dist_coeff", 0},
    {Lens, "lens_dist_cube_coeff", 0},
    {Heat, "hh_ly1_minIntensity", 0},
    {Heat, "hh_ly1_maxIntensity", 0},
    {Heat, "hh_ly2_minIntensity", 0},
    {Heat, "hh_ly2_maxIntensity", 0},
    {Heat, "hh_ly3_minIntensity", 0},
    {Heat, "hh_ly3_maxIntensity", 0},
    {Heat, "hh_ly4_minIntensity", 0},
    {Heat, "hh_ly4_maxIntensity", 0},
};
constexpr unsigned varCount = sizeof variables / sizeof variables[0];
static_assert(varCount == 26);

// Same ASCII-folded Jenkins hash as vise.joaat.
constexpr uint32_t hashName(const char* name) {
    uint32_t h = 0;
    for (; *name; ++name) {
        h += (*name >= 'A' && *name <= 'Z') ? *name + 32 : *name;
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    return h + (h << 15);
}

struct Name { uint32_t hash, index; };
constexpr unsigned maxNames = 8192;
struct Slots {
    uint32_t index[varCount]{};
    bool resolve(const Name* names, unsigned count) {
        if (!names || count < varCount || count > maxNames) return false;
        for (unsigned i = 0; i < varCount; ++i) {
            uint32_t hash = hashName(variables[i].name);
            unsigned matches = 0;
            for (unsigned j = 0; j < count; ++j) {
                if (hash == names[j].hash) {
                    index[i] = names[j].index;
                    ++matches;
                }
            }
            if (matches != 1 || index[i] >= maxNames) return false;
            for (unsigned j = 0; j < i; ++j) if (index[j] == index[i]) return false;
        }
        return true;
    }
};

inline float blend(float game, float neutral, float keep) {
    if (keep == 0) return neutral;
    if (keep == 1) return game;
    return neutral + keep * (game - neutral);
}
} // namespace nf
