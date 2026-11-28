#ifndef FIFA98_WIDESCREEN_H
#define FIFA98_WIDESCREEN_H

/* Called by the match renderer hooks each time the 3D match draws a frame.
 * The widescreen view presents wide only while that keeps happening, so 2D
 * screens shown with the match engine resident stay 4:3. */
void fifa98_note_match_render(void);

/* Nonzero while the match engine (BECODE.BIN) is the code loaded over the
 * region the front end shares with it. */
int fifa98_match_engine_resident(void);

#endif
