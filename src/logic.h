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

int st_phase(int angle, int x, int y);             /* position along the flow axis: x, x-y, y, x+y */
long long st_ref_phase(int angle, int dir, int x, int y, long long off);
int st_tile(int wa, int wb);                       /* tile size: a multiple of wa+wb, >= 8 */
int st_is_a(int angle, int x, int y, int wa, int wb);  /* tile cell rule, no motion */
void st_origin(int angle, int dir, long long off, int tile, int *ox, int *oy);
int st_ref(int angle, int dir, int x, int y, long long off, int wa, int wb); /* direct rule */

/* White/black only.  Level 0..255 of the pixel whose phase interval is [u, u+1): the
 * boundaries are linear ramps of `edge` tenths of a pixel (1..10), box-filtered over the pixel.
 * prio = 1 keeps the whole white band at 255 and puts the ramp inside the black band. */
int st_gray(int u, int wa, int wb, int edge, int prio);
int st_level(int angle, int x, int y, int wa, int wb, int aa, int edge, int prio);

/* Edge fade: alpha 0..255 of a pixel d rows from the edge (0 = outermost) for a fade width of
 * blur pixels (smoothstep), and the gamma-aware (linear light) mix of white and black weighted by
 * their widths, as a grey level. */
int st_fade_alpha(int d, int blur);
int st_mix(int wa, int wb);

/* ---- any angle (rotation): the field is u(x, y) = d . (p - pivot) - flow + comp, with
 * d = (cos t, -sin t) the flow direction (t counter-clockwise, as above) and widths measured
 * along d.  A frame is drawn as one copy per row (per column when |d.y| > |d.x|) of a long line of
 * levels sampled at quarter-pixel phases; the copy offset and phase are st_rot_line. ---- */
int st_f(double u, int wa, int wb, int aa, int edge, int prio);   /* level 0..255 at real phase u */
double st_rot_u(double t, double px, double py, double flow, double comp, int x, int y);
double st_rot_k(double t, double px, double py, double flow, double comp);   /* u = cx*x + cy*y - k */
void st_rot_line(double cmain, double cother, double k, int line, int *m, int *j);
void st_rot_tex(unsigned char *out, int len, int k0, double cmain, int j,
                int wa, int wb, int aa, int edge, int prio);

/* ---- slow random change (the Android "ゆっくりランダムに変化"): flow speed within +-20 px/s,
 * rotation speed within +-5 deg/s, and a pivot that wanders on screen; all smooth in t ---- */
double st_flow_speed(double t, unsigned long long seed);
double st_rot_speed(double t, unsigned long long seed);
void st_pivot(double t, double w, double h, unsigned long long seed, double out[2]);

/* Split w x h into up to n rectangles (random binary cuts, deterministic for a seed),
 * each with a random angle and direction.  Returns the number of regions. */
int st_split(Region *out, int n, int w, int h, unsigned seed);

#endif
