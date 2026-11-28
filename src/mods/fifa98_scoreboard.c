#include <stdint.h>

#include "cpu_state.h"
#include "func_override.h"
#include "mod_plugins.h"

/*
 * The match scoreboard (half and clock, team names, score) sits in the
 * top-left corner of the 4:3 frame. 0x8011C250(ot) draws it each frame: it
 * links six fixed panel packets into one ordering-table entry and prints its
 * text through the HUD text routine, which takes one 0x28-byte glyph quad per
 * character from a per-frame pool whose next-free pointer is at
 * GLYPH_POOL_NEXT. The glyphs taken while the drawer runs are therefore
 * exactly the scoreboard's text. Wrapping the drawer anchors the panel and
 * those glyphs to the left edge, so the native-wide renderer moves the whole
 * scoreboard into the wide frame's corner at its original distance from the
 * edge. No guest data changes; at 4:3 the wrap declines.
 */

#define PLUGIN_ID "fifa98.widescreen"
#define SCOREBOARD_DRAWER 0x8011C250u
#define GLYPH_POOL_NEXT 0x80137A44u
#define GLYPH_STRIDE 0x28u
#define ANCHOR_LEFT (-1)

/* P_TAG addresses of the panel packets the drawer links. */
static const uint32_t k_panel[] = {
    0x801395C8u, 0x80139E28u, 0x80139F40u, 0x80139F80u, 0x80139FA8u, 0x80139FC8u,
};

static int fifa98_scoreboard_override(CPUState* cpu) {
    if (psx_mod_widescreen_x_margin() <= 0) return 0;
    const uint32_t first_glyph = psx_mod_read_word(GLYPH_POOL_NEXT);
    func_override_call_original(cpu);
    const uint32_t end_glyph = psx_mod_read_word(GLYPH_POOL_NEXT);

    /* Unlinked packets are never drawn, so anchoring every panel packet
     * covers whichever ones the drawer linked this frame. */
    for (uint32_t i = 0; i < sizeof k_panel / sizeof k_panel[0]; ++i)
        psx_mod_anchor_hud_primitive(k_panel[i], ANCHOR_LEFT);
    for (uint32_t glyph = first_glyph; glyph + GLYPH_STRIDE <= end_glyph; glyph += GLYPH_STRIDE)
        psx_mod_anchor_hud_primitive(glyph, ANCHOR_LEFT);
    return 1;
}

PSX_MOD_CONSTRUCTOR(fifa98_register_scoreboard) {
    static const uint32_t drawer_words[] = {0x27BDFFC8u, 0xAFB00020u, 0x3C108005u, 0x26104440u};
    /* The original runs inside the wrap and charges its own cycles. */
    (void)psx_mod_register_function_override(PLUGIN_ID, SCOREBOARD_DRAWER,
                                             fifa98_scoreboard_override, drawer_words, 4,
                                             FO_CREDIT_SELF);
}
