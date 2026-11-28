#include <stdint.h>

#include "cpu_state.h"
#include "fifa98_widescreen.h"
#include "func_override.h"
#include "gpu.h"
#include "mod_plugins.h"

/*
 * Three screen-space quads span the 512-pixel buffer behind the match:
 *
 *   0x800DB3FC  links the gouraud sky from the top of the screen down to the
 *               horizon line (0x80137A9C), only while the horizon is below
 *               the top. Its packet pointer is at SKY_PACKET_POINTER.
 *   0x800DB4A0  links the flat backdrop, drawn first each frame, with its top
 *               edge on the horizon line (0x80137A9C, clamped to 0). Its
 *               packet pointer is at BACKDROP_PACKET_POINTER.
 *   0x800DB6C8  links the translucent gouraud haze above the horizon (skipped
 *               while the byte at 0x8012F818 is set), packet pointer at
 *               HAZE_PACKET_POINTER. Only its Y halves change per frame; the
 *               X halves keep the 0 and 512 the match setup wrote.
 *
 * Unprojected, none reaches the native-wide margins: the sky and backdrop
 * left the clear colour there and the haze ended in a visible seam at the old
 * 4:3 edges. The sky and backdrop are tagged as authored backgrounds, which the
 * native-wide renderer stretches without touching guest data. The renderer
 * stretches only opaque primitives, so the haze instead gets its left and
 * right X widened by the live margin after the original linked it, and the
 * setup values back once the margin is zero. The GPU drops a polygon wider
 * than 1023 pixels, so the haze widens by at most HAZE_MAX_WIDEN per side.
 * At 4:3 all three wraps decline.
 */

#define PLUGIN_ID "fifa98.widescreen"
#define HORIZON 0x80137A9Cu
#define SKY_LINKER 0x800DB3FCu
#define SKY_PACKET_POINTER 0x801393F0u
#define BACKDROP_LINKER 0x800DB4A0u
#define BACKDROP_PACKET_POINTER 0x801393F8u
#define HAZE_LINKER 0x800DB6C8u
#define HAZE_PACKET_POINTER 0x801393F4u
#define SCREEN_W 512
#define HAZE_MAX_WIDEN ((1023 - SCREEN_W) / 2)

/* PolyG4: the X half of each vertex word; vertices 0 and 2 on the left. */
static const uint32_t k_haze_x[4] = {0x08u, 0x10u, 0x18u, 0x20u};

static void set_haze_edges(uint32_t packet, int32_t left, int32_t right) {
    for (int i = 0; i < 4; ++i)
        psx_mod_write_half(packet + k_haze_x[i], (uint16_t)(i % 2 == 0 ? left : right));
}

static int fifa98_sky_override(CPUState* cpu) {
    if (psx_mod_widescreen_x_margin() <= 0) return 0;
    func_override_call_original(cpu);
    /* 0x800DB41C: no sky is linked while the horizon is at or above the top. */
    if ((int32_t)psx_mod_read_word(HORIZON) > 0)
        gpu_ws_tag_background_prim(psx_mod_read_word(SKY_PACKET_POINTER));
    return 1;
}

static int fifa98_backdrop_override(CPUState* cpu) {
    /* The renderer links the backdrop once per drawn match frame, so this is
     * also where the widescreen view learns the 3D match is on screen. */
    fifa98_note_match_render();
    if (psx_mod_widescreen_x_margin() <= 0) return 0;
    func_override_call_original(cpu);
    gpu_ws_tag_background_prim(psx_mod_read_word(BACKDROP_PACKET_POINTER));
    return 1;
}

static int fifa98_haze_override(CPUState* cpu) {
    const int32_t m = psx_mod_widescreen_x_margin();
    const uint32_t packet = psx_mod_read_word(HAZE_PACKET_POINTER);
    if (m <= 0) {
        if ((int16_t)psx_mod_read_half(packet + k_haze_x[0]) != 0)
            set_haze_edges(packet, 0, SCREEN_W);
        return 0;
    }
    func_override_call_original(cpu);
    const int32_t widen = m < HAZE_MAX_WIDEN ? m : HAZE_MAX_WIDEN;
    set_haze_edges(packet, -widen, SCREEN_W + widen);
    return 1;
}

PSX_MOD_CONSTRUCTOR(fifa98_register_backdrop) {
    static const uint32_t sky_words[] = {0x27BDFFE0u, 0xAFB10014u, 0x3C118013u, 0x26317A9Cu};
    static const uint32_t backdrop_words[] = {0x27BDFFE0u, 0xAFB10014u, 0x3C118013u, 0x8E317A9Cu};
    static const uint32_t haze_words[] = {0x3C028013u, 0x9042F818u, 0x27BDFFE8u, 0x14400042u};
    /* The originals run inside the wraps and charge their own cycles. */
    (void)psx_mod_register_function_override(PLUGIN_ID, SKY_LINKER, fifa98_sky_override, sky_words,
                                             4, FO_CREDIT_SELF);
    (void)psx_mod_register_function_override(PLUGIN_ID, BACKDROP_LINKER, fifa98_backdrop_override,
                                             backdrop_words, 4, FO_CREDIT_SELF);
    (void)psx_mod_register_function_override(PLUGIN_ID, HAZE_LINKER, fifa98_haze_override,
                                             haze_words, 4, FO_CREDIT_SELF);
}
