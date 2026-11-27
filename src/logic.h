/* Stripe pixel rule and region split.  No Windows calls, so it is unit-tested natively. */
#ifndef LOGIC_H
#define LOGIC_H

#define MAX_REGIONS 64

/* Angle = direction of flow, counter-clockwise, screen y points down.
 *   0 : stripes are vertical,   flow left/right          (c = (1, 0))
 *   1 : 45 deg, stripes "\",    flow up-right/down-left  (c = (1,-1))
 *   2 : 90 deg, stripes are horizontal, flow up/down     (c = (0, 1))
 *   3 : 135 deg, stripes "/",   flow up-left/down-right  (c = (1, 1))
 * Widths and speed are measured along the x axis (y axis for 0/90).  dir = +1 is the
 * first direction named above, -1 the opposite. */
typedef struct { int x, y, w, h, angle, dir; } Region;

int st_tile(int wa, int wb);                       /* tile size: a multiple of wa+wb, >= 8 */
int st_is_a(int angle, int x, int y, int wa, int wb);  /* tile cell rule, no motion */
void st_origin(int angle, int dir, long long off, int tile, int *ox, int *oy);
int st_ref(int angle, int dir, int x, int y, long long off, int wa, int wb); /* direct rule */

/* Split w x h into up to n rectangles (random binary cuts, deterministic for a seed),
 * each with a random angle and direction.  Returns the number of regions. */
int st_split(Region *out, int n, int w, int h, unsigned seed);

#endif
