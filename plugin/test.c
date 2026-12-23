// Offline checks of the mask logic: circles, squircles and notches in, squares out.
#include <assert.h>
#include <math.h>
#include <stdio.h>
#define DEV
#include "square.c"
static uint8_t seen[512 * 512]; static size_t seen_len; static uint64_t seen_color;
static void fake_mask(void *o, const uint8_t *s, size_t l, size_t a, size_t b, const uint8_t *m, size_t ml, uint32_t w, uint32_t h) { (void)o;(void)s;(void)l;(void)a;(void)b;(void)w;(void)h; seen_len = ml; if (m) memcpy(seen, m, ml); }
static void fake_cover(struct bytes *o, void *t, uint32_t w, uint32_t h) { (void)t; memset(o->ptr, 7, w * h); o->len = w * h; o->cap = o->len; }
static struct bytes badge; static uint8_t store[96 * 96];
static void *fake_shape(void *a, void *b, void *c, uint64_t color, uint32_t w, uint32_t h) { (void)a;(void)b;(void)c; seen_color = color; badge.ptr = store; cover_square(&badge, NULL, w, h); return store; }
static uint8_t m[512 * 512];
static void disc(int n, float r, int notch_right, int notch_bottom, float nc, float nr) {
  for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
    float dx = x + .5f - n / 2.f, dy = y + .5f - n / 2.f; bool in;
    float ax = fmaxf(fabsf(dx) - (n / 2.f - r), 0), ay = fmaxf(fabsf(dy) - (n / 2.f - r), 0); in = hypotf(ax, ay) <= r;
    if (nr > 0) { float cx = notch_right ? nc : n - nc, cy = notch_bottom ? nc : n - nc; if (hypotf(x + .5f - cx, y + .5f - cy) < nr) in = false; }
    m[y * n + x] = in ? 255 : 0; }
}
static int zeros(int n) { int z = 0; for (int i = 0; i < n * n; i++) z += seen[i] == 0; return z; }
int main(void) {
  mask_original = fake_mask; cover_original = fake_cover; shape_original = fake_shape;
  disc(64, 32, 0, 0, 0, 0); mask_square(0, 0, 0, 64, 64, m, 64 * 64, 64, 64); assert(zeros(64) == 0);            // plain avatar
  disc(80, 24, 0, 0, 0, 0); mask_square(0, 0, 0, 80, 80, m, 80 * 80, 80, 80); assert(zeros(80) == 0);            // server icon
  disc(64, 32, 1, 1, 54, 14); mask_square(0, 0, 0, 64, 64, m, 64 * 64, 64, 64);                                  // presence badge
  int z = zeros(64); assert(z > 150 && z < 350 && seen[63 * 64 + 63] == 0 && seen[0] == 255 && seen[63] == 255 && seen[63 * 64] == 255);
  int side = 0; while (seen[63 * 64 + 63 - side] == 0) side++; assert(side * side == z); printf("badge notch %d px of 64\n", side);
  disc(80, 24, 1, 0, 68, 18); mask_square(0, 0, 0, 80, 80, m, 80 * 80, 80, 80);                                  // voice badge
  assert(seen[79] == 0 && seen[0] == 255 && seen[79 * 80 + 79] == 255 && seen[79 * 80] == 255); printf("voice notch %d of 6400\n", zeros(80));
  mask_square(0, 0, 0, 64, 64, m, 10, 64, 64); assert(seen_len == 10);                                           // unexpected length passes through
  mask_square(0, 0, 0, 64, 64, NULL, 0, 64, 64); assert(seen_len == 0);
  shape_square(0, 0, 0, 0xffda3e4401ull & 0 ? 0 : (0xffull << 32 | 0x44ull << 24 | 0x3eull << 16 | 0xdaull << 8 | 1), 19, 19);
  assert(seen_color == (0xffull << 32 | 0x7eull << 24 | 0x64ull << 16 | 0xd8ull << 8 | 1) && store[0] == 0 && store[19 * 19 - 1] == 255 && !in_badge);  // dnd -> vague red, filled
  shape_square(0, 0, 0, 0xffffffff01ull, 19, 19); assert(seen_color == 0xffffffff01ull && store[0] == 7);          // other icons untouched
  puts("ok"); }
