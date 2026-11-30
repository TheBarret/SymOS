#ifndef LIB_COLOR_H
#define LIB_COLOR_H

#include <stdbool.h>
#include <stdint.h>

/* codebase: 0.3.0 */

/* VGA-compatible 16-color palette. */
typedef enum {
    COLOR_BLACK         = 0,
    COLOR_BLUE          = 1,
    COLOR_GREEN         = 2,
    COLOR_CYAN          = 3,
    COLOR_RED           = 4,
    COLOR_MAGENTA       = 5,
    COLOR_BROWN         = 6,
    COLOR_LIGHT_GRAY    = 7,
    COLOR_DARK_GRAY     = 8,
    COLOR_LIGHT_BLUE    = 9,
    COLOR_LIGHT_GREEN   = 10,
    COLOR_LIGHT_CYAN    = 11,
    COLOR_LIGHT_RED     = 12,
    COLOR_LIGHT_MAGENTA = 13,
    COLOR_YELLOW        = 14,
    COLOR_WHITE         = 15,
} color_t;

#define COLOR_COUNT 16

typedef struct {
    uint8_t r, g, b;
} color_rgb_t;

/* Return the canonical RGB value for a palette entry. Index is masked to 4 bits, so out-of-range input is safe. */
color_rgb_t color_to_rgb(color_t c);

/* Nearest palette entry to an arbitrary RGB triple (squared Euclidean distance in sRGB space). */
color_t color_from_rgb(uint8_t r, uint8_t g, uint8_t b);

/* Blend two palette colors. `alpha` is 0..255 where 0 = a, 255 = b. Result is snapped to the nearest palette entry. */
color_t color_blend(color_t a, color_t b, uint8_t alpha);

/* Perceptual brightness (ITU-R BT.601 luma), 0..255. */
uint8_t color_luma(color_t c);

/* True if the color reads as "bright" against a black background. */
bool color_is_bright(color_t c);

/* Lighten/darken by snapping to the nearest palette entry that is strictly brighter/darker in luma. Returns `c` if none exists. */
color_t color_lighten(color_t c);
color_t color_darken(color_t c);

/* Complement in RGB space, snapped to nearest palette entry. */
color_t color_invert(color_t c);

/* Best foreground (BLACK or WHITE) for readable text on `bg`. */
color_t color_contrast_fg(color_t bg);

/* * * Flanterm back-end (conversions) * * */

/* Split a palette color into fbcon's (colour, bright) pair. colour is 0..7; bright selects the high-intensity half. */
static inline void color_to_fbcon(color_t c, uint8_t *colour, bool *bright)
{
    uint8_t v = (uint8_t)c & 15u;
    if (colour) *colour = v & 7u;
    if (bright) *bright = (v & 8u) != 0u;
}

/* Recombine fbcon's (colour, bright) pair into a palette color. `colour` is masked to 3 bits, so garbage input is safe. */
static inline color_t color_from_fbcon(uint8_t colour, bool bright)
{
    uint8_t v = (uint8_t)(colour & 7u);
    return (color_t)(bright ? (v | 8u) : v);
}

/* Pack an RGB triple to 0x00RRGGBB. */
static inline uint32_t color_rgb_pack(uint8_t r, uint8_t g, uint8_t b)
{
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

/* Unpack 0x00RRGGBB (or 0x00BBGGRR under COLOR_FBCON_RGB_IS_BGR). */
static inline color_rgb_t color_rgb_unpack(uint32_t packed)
{
#ifdef COLOR_FBCON_RGB_IS_BGR
    return (color_rgb_t){
        .r = (uint8_t)( packed        & 0xFFu),
        .g = (uint8_t)((packed >>  8) & 0xFFu),
        .b = (uint8_t)((packed >> 16) & 0xFFu),
    };
#else
    return (color_rgb_t){
        .r = (uint8_t)((packed >> 16) & 0xFFu),
        .g = (uint8_t)((packed >>  8) & 0xFFu),
        .b = (uint8_t)( packed        & 0xFFu),
    };
#endif
}

/* Palette color -> packed RGB using the canonical VGA palette. */
static inline uint32_t color_to_rgb_packed(color_t c)
{
    color_rgb_t v = color_to_rgb(c);
    return color_rgb_pack(v.r, v.g, v.b);
}

/* Packed RGB -> nearest palette color. */
static inline color_t color_from_rgb_packed(uint32_t packed)
{
    color_rgb_t v = color_rgb_unpack(packed);
    return color_from_rgb(v.r, v.g, v.b);
}

#endif /* LIB_COLOR_H */
