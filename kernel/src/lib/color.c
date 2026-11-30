#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <lib/color.h>

/* codebase: 0.3.0 */

/* Classic VGA 16-color palette in sRGB. */
static const color_rgb_t PALETTE[COLOR_COUNT] = {
    [COLOR_BLACK]         = {  0,   0,   0},
    [COLOR_BLUE]          = {  0,   0, 170},
    [COLOR_GREEN]         = {  0, 170,   0},
    [COLOR_CYAN]          = {  0, 170, 170},
    [COLOR_RED]           = {170,   0,   0},
    [COLOR_MAGENTA]       = {170,   0, 170},
    [COLOR_BROWN]         = {170,  85,   0},
    [COLOR_LIGHT_GRAY]    = {170, 170, 170},
    [COLOR_DARK_GRAY]     = { 85,  85,  85},
    [COLOR_LIGHT_BLUE]    = { 85,  85, 255},
    [COLOR_LIGHT_GREEN]   = { 85, 255,  85},
    [COLOR_LIGHT_CYAN]    = { 85, 255, 255},
    [COLOR_LIGHT_RED]     = {255,  85,  85},
    [COLOR_LIGHT_MAGENTA] = {255,  85, 255},
    [COLOR_YELLOW]        = {255, 255,  85},
    [COLOR_WHITE]         = {255, 255, 255},
};

static inline uint32_t rgb_dist2(uint8_t r1, uint8_t g1, uint8_t b1,
                                 uint8_t r2, uint8_t g2, uint8_t b2)
{
    int dr = (int)r1 - (int)r2;
    int dg = (int)g1 - (int)g2;
    int db = (int)b1 - (int)b2;
    return (uint32_t)(dr * dr + dg * dg + db * db);
}

color_rgb_t color_to_rgb(color_t c)
{
    return PALETTE[c & (COLOR_COUNT - 1)];
}

color_t color_from_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    uint32_t best = UINT32_MAX;
    color_t  idx  = COLOR_BLACK;

    for (int i = 0; i < COLOR_COUNT; i++) {
        uint32_t d = rgb_dist2(r, g, b,
                               PALETTE[i].r, PALETTE[i].g, PALETTE[i].b);
        if (d < best) {
            best = d;
            idx  = (color_t)i;
        }
    }
    return idx;
}

/* Luma per ITU-R BT.601 (integer, no floats — freestanding friendly). */
static inline uint8_t luma_of(color_rgb_t c)
{
    return (uint8_t)((c.r * 299u + c.g * 587u + c.b * 114u) / 1000u);
}

uint8_t color_luma(color_t c)
{
    return luma_of(color_to_rgb(c));
}

color_t color_blend(color_t a, color_t b, uint8_t alpha)
{
    if (alpha == 0)   return a;
    if (alpha == 255) return b;

    color_rgb_t ca = color_to_rgb(a);
    color_rgb_t cb = color_to_rgb(b);

    /* Rounded linear interpolation: (ca*(255-a) + cb*a) / 255. */
    uint8_t tr = (uint8_t)((ca.r * (255u - alpha) + cb.r * alpha) / 255u);
    uint8_t tg = (uint8_t)((ca.g * (255u - alpha) + cb.g * alpha) / 255u);
    uint8_t tb = (uint8_t)((ca.b * (255u - alpha) + cb.b * alpha) / 255u);

    return color_from_rgb(tr, tg, tb);
}

bool color_is_bright(color_t c)
{
    return luma_of(color_to_rgb(c)) >= 128u;
}

color_t color_lighten(color_t c)
{
    uint8_t base = luma_of(color_to_rgb(c));
    if (base == 255u) return c;

    uint32_t best_d = UINT32_MAX;
    color_t  best   = c;

    for (int i = 0; i < COLOR_COUNT; i++) {
        uint8_t l = luma_of(PALETTE[i]);
        if (l <= base) continue;
        uint32_t d = (uint32_t)(l - base);
        if (d < best_d) { best_d = d; best = (color_t)i; }
    }
    return best;
}

color_t color_darken(color_t c)
{
    uint8_t base = luma_of(color_to_rgb(c));
    if (base == 0u) return c;

    uint32_t best_d = UINT32_MAX;
    color_t  best   = c;

    for (int i = 0; i < COLOR_COUNT; i++) {
        uint8_t l = luma_of(PALETTE[i]);
        if (l >= base) continue;
        uint32_t d = (uint32_t)(base - l);
        if (d < best_d) { best_d = d; best = (color_t)i; }
    }
    return best;
}

color_t color_invert(color_t c)
{
    color_rgb_t v = color_to_rgb(c);
    return color_from_rgb((uint8_t)(255u - v.r),
                          (uint8_t)(255u - v.g),
                          (uint8_t)(255u - v.b));
}

color_t color_contrast_fg(color_t bg)
{
    return color_is_bright(bg) ? COLOR_BLACK : COLOR_WHITE;
}
