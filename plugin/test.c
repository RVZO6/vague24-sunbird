// Offline checks of the mask logic: circles, squircles and notches in, squares out.
#include <assert.h>
#include <math.h>
#include <stdio.h>
#define DEV 1
#include "square.c"
static uint8_t seen[512 * 512]; static size_t seen_len; static uint64_t seen_color;
static void fake_mask(void *o, const uint8_t *s, size_t l, size_t a, size_t b, const uint8_t *m, size_t ml, uint32_t w, uint32_t h) { (void)o;(void)s;(void)l;(void)a;(void)b;(void)w;(void)h; seen_len = ml; if (m) memcpy(seen, m, ml); }
static void *fake_tint(const uint8_t *c, size_t l, void *p, uint64_t color, uint32_t w, uint32_t h, void *o) { (void)p;(void)w;(void)h;(void)o; seen_color = color; seen_len = l; memcpy(seen, c, l); return seen; }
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
  mask_original = fake_mask; tint_original = fake_tint;
  disc(64, 32, 0, 0, 0, 0); mask_square(0, 0, 0, 64, 64, m, 64 * 64, 64, 64); assert(zeros(64) == 0);            // plain avatar
  disc(80, 24, 0, 0, 0, 0); mask_square(0, 0, 0, 80, 80, m, 80 * 80, 80, 80); assert(zeros(80) == 0);            // server icon
  disc(64, 32, 1, 1, 54, 14); mask_square(0, 0, 0, 64, 64, m, 64 * 64, 64, 64);                                  // presence badge
  int z = zeros(64); assert(z > 150 && z < 350 && seen[63 * 64 + 63] == 0 && seen[0] == 255 && seen[63] == 255 && seen[63 * 64] == 255);
  int side = 0; while (seen[63 * 64 + 63 - side] == 0) side++; assert(side * side == z); printf("badge notch %d px of 64\n", side);
  disc(80, 24, 1, 0, 68, 18); mask_square(0, 0, 0, 80, 80, m, 80 * 80, 80, 80);                                  // voice badge
  assert(seen[79] == 0 && seen[0] == 255 && seen[79 * 80 + 79] == 255 && seen[79 * 80] == 255); printf("voice notch %d of 6400\n", zeros(80));
  mask_square(0, 0, 0, 64, 64, m, 10, 64, 64); assert(seen_len == 10);                                           // unexpected length passes through
  mask_square(0, 0, 0, 64, 64, NULL, 0, 64, 64); assert(seen_len == 0);
  uint64_t dnd = 0xffull << 32 | 0x44ull << 24 | 0x3eull << 16 | 0xdaull << 8 | 1, white = 0xffffffff01ull, green = 0xffull << 32 | 0x60ull << 24 | 0x9eull << 16 | 0x3dull << 8 | 1;
  disc(19, 9.5f, 0, 0, 0, 0); tint_square(m, 19 * 19, NULL, dnd, 19, 19, NULL);
  assert(seen_color == (0xffull << 32 | 0x7eull << 24 | 0x64ull << 16 | 0xd8ull << 8 | 1) && seen[0] == 0 && seen[19 * 19 - 1] == 255 && m[19 * 19 - 1] == 0);  // dnd -> vague red, filled, on a copy
  tint_square(m, 19 * 19, NULL, white, 19, 19, NULL); assert(seen_color == white && !memcmp(seen, m, 19 * 19));     // a disc in another colour is left
  const int sizes[] = {36, 43, 57, 58, 72, 144, 400};
  for (int i = 0; i < 7; i++) for (int inset = 0; inset < 2; inset++) for (int badge = 0; badge < 2; badge++) {
    int n = sizes[i]; float t = n / 16.f + (n < 48), r = n / 2.f - inset * t;
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
      float a = hypotf(x + .5f - n / 2.f, y + .5f - n / 2.f), v = fminf(fmaxf(r - a + .5f, 0), 1) * fminf(fmaxf(a - (r - t) + .5f, 0), 1);
      if (badge && hypotf(x + .5f - n * .845f, y + .5f - n * .845f) < n * .2f) v = 0;
      m[y * n + x] = (uint8_t)(v * 255); }
    tint_square(m, n * n, NULL, green, n, n, NULL); int in = (int)(inset * t + t / 2), f = n - 1 - in;
    assert(seen[in * n + in] > 100 && seen[in * n + f] > 100 && seen[f * n + in] > 100);       // three corners
    assert((seen[f * n + f] > 100) == !badge);                                                 // the badge's
    assert(seen[n / 2 * n + n / 2] == 0 && seen[in * n + n / 2] == m[in * n + n / 2]);          // hollow, as thick as before
    if (!badge) for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) assert(seen[y * n + x] == seen[x * n + y]);
  }
  disc(58, 29, 0, 0, 0, 0); tint_square(m, 58 * 58, NULL, green, 58, 58, NULL); assert(!memcmp(seen, m, 58 * 58));   // a solid disc is no ring
  memset(m, 0, 72 * 72); for (int i = 0; i < 72; i++) m[36 * 72 + i] = m[i * 72 + 36] = i > 20 && i < 50 ? 255 : 0;
  tint_square(m, 72 * 72, NULL, white, 72, 72, NULL); assert(!memcmp(seen, m, 72 * 72));                          // nor is a plus sign
  tint_square(m, 72 * 71, NULL, white, 72, 72, NULL); assert(seen_len == 72 * 71);                                // odd length passes through
  puts("ok"); }
