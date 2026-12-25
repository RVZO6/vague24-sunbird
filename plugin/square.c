// Vague24 squares: the parts of system24's "unrounding" that a Sunbird theme
// cannot reach. Discord cuts server icons and avatars to shape on the CPU, by
// multiplying their pixels with an alpha mask, and draws presence badges and the
// ring around someone talking by filling one with a colour. This hands it square
// ones instead.
#include <mach-o/dyld.h>
#include <mach-o/getsect.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct ins { uint32_t value, mask; };
#include "sigs.h"

typedef void (*reply_fn)(void *, const uint8_t *, size_t);
struct api {
  uint32_t version;
  size_t context;
  void (*log)(size_t, uint32_t, const uint8_t *, size_t);
  int32_t (*hook)(size_t, void *, void *, void **);
  int32_t (*unhook)(size_t, void *);
  int32_t (*query)(size_t, const uint8_t *, size_t, reply_fn, void *);
  void *observe_draw;
  void (*redraw)(size_t);
};

// system24 draws presence as an 8px square with a 1.6px gap, hanging 2.4px off
// a 32px avatar, where Discord has a 10px disc in a 12px notch. The theme moves
// the badge out.
#define BADGE_FILL .8f
#define BADGE_NOTCH .64f
// The same notch, of the avatar's width: 8px less 2.4px, and the gap, of 32px.
#define RING_NOTCH .225f

static void (*mask_original)(void *, const uint8_t *, size_t, size_t, size_t, const uint8_t *, size_t, uint32_t, uint32_t);
struct bytes { size_t cap; uint8_t *ptr; size_t len; };
static void *(*tint_original)(const uint8_t *, size_t, void *, uint64_t, uint32_t, uint32_t, void *);
static struct bytes (*blob_original)(void *, void *, void *, size_t, size_t, void *);

static bool clear_at(const uint8_t *mask, uint32_t w, uint32_t h, float x, float y) {
  return mask[(uint32_t)(y * h) * (size_t)w + (uint32_t)(x * w)] < 128;
}

// Cuts the notch a badge sits in out of one corner. The notch in Discord's mask
// is a circle; its box is found by walking from the middle along the badge's
// centre lines.
// `keep` shrinks it towards the corner, for a badge drawn smaller than Discord's.
static void notch(uint8_t *out, const uint8_t *mask, uint32_t w, uint32_t h, bool right, bool bottom, float keep) {
  uint32_t cx = right ? w * 85 / 100 : w * 15 / 100, cy = bottom ? h * 85 / 100 : h * 15 / 100;
  int32_t dx = right ? 1 : -1, dy = bottom ? 1 : -1;
  int32_t x = w / 2, y = h / 2;
  while (x > 0 && x < (int32_t)w - 1 && mask[cy * (size_t)w + x] >= 128) x += dx;
  while (y > 0 && y < (int32_t)h - 1 && mask[y * (size_t)w + cx] >= 128) y += dy;
  uint32_t nw = (uint32_t)((right ? (int32_t)w - x : x + 1) * keep + .5f), nh = (uint32_t)((bottom ? (int32_t)h - y : y + 1) * keep + .5f);
  uint32_t x0 = right ? w - nw : 0, x1 = x0 + nw, y0 = bottom ? h - nh : 0, y1 = y0 + nh;
  for (uint32_t row = y0; row < y1; row++) memset(out + row * (size_t)w + x0, 0, x1 - x0);
}

// Fills `out` with the square a mask is cut from, less its notches. False for
// what isn't a whole icon: odd sizes, and rings, whose centre is clear.
static bool square_up(uint8_t *out, const uint8_t *mask, size_t len, uint32_t w, uint32_t h) {
  if (w < 8 || h < 8 || w > 1024 || h > 1024 || len != (size_t)w * h || clear_at(mask, w, h, .5f, .5f)) return false;
  memset(out, 255, len);
  // A circle clears its corners where a server icon's squircle doesn't.
  float keep = clear_at(mask, w, h, .1f, .1f) ? BADGE_NOTCH : 1;
  // Inside both the circle and the squircle, so only a notch clears these.
  for (int right = 0; right < 2; right++)
    for (int bottom = 0; bottom < 2; bottom++)
      if (clear_at(mask, w, h, right ? .81f : .19f, bottom ? .81f : .19f)) notch(out, mask, w, h, right, bottom, keep);
  return true;
}

static void mask_square(void *out, const uint8_t *src, size_t len, size_t sw, size_t sh, const uint8_t *mask, size_t mask_len, uint32_t w, uint32_t h) {
  uint8_t *square = mask && mask_len && mask_len <= 1 << 20 ? malloc(mask_len) : NULL;
  if (square && square_up(square, mask, mask_len, w, h)) mask = square;
  mask_original(out, src, len, sw, sh, mask, mask_len, w, h);
  free(square);
}

// The shape itself, which a colour fills for the home button and folders.
static struct bytes blob_square(void *shape, void *cut, void *more, size_t w, size_t h, void *ctx) {
  struct bytes made = blob_original(shape, cut, more, w, h, ctx);
  if (made.cap == SIZE_MAX || !made.len || made.len > 1 << 20) return made;
  uint8_t *square = malloc(made.len);
  if (square && square_up(square, made.ptr, made.len, (uint32_t)w, (uint32_t)h)) memcpy(made.ptr, square, made.len);
  free(square);
  return made;
}

// Discord's fixed presence colours, as 0xRRGGBB, and system24's.
static const struct { uint32_t from, to; } BADGES[] = {
  {0x45a366, 0x7fa563}, {0x43a25a, 0x7fa563}, {0xffc04e, 0xf3be7c}, {0xca9654, 0xf3be7c}, {0xda3e44, 0xd8647e},
  {0xd83a41, 0xd8647e}, {0x84858d, 0x606079}, {0x82838b, 0x606079}, {0x9147ff, 0xbb9dbd},
};

// Fills `out` with a square ring as thick as the round one in `cover`: what the
// ring has from its left edge inwards goes around all four sides. False for
// anything but a round ring.
static bool square_ring(uint8_t *out, const uint8_t *cover, uint32_t w, uint32_t h) {
  uint32_t half = w / 2, peak = 0;
  if (w != h || w < 8 || !clear_at(cover, w, h, .5f, .5f) || !clear_at(cover, w, h, .05f, .05f)) return false;
  const uint8_t *side = cover + half * (size_t)w;
  for (uint32_t d = 0; d < half; d++) {
    if (abs(side[d] - side[w - 1 - d]) > 48 || abs(side[d] - cover[d * (size_t)w + half]) > 48) return false;
    if (side[d] > side[peak]) peak = d;
  }
  // The ring is near the edge, and nothing is inside it.
  if (side[peak] < 128 || peak > w / 5) return false;
  for (uint32_t d = w / 4; d < half; d++) if (side[d] > 32) return false;
  // Still a ring halfway round: 0.7071 along the diagonal.
  uint32_t near = (uint32_t)(half - (half - peak) * .7071f), far = w - 1 - near;
  if (!near || cover[near * (size_t)w + near] + cover[(near - 1) * (size_t)w + near - 1] + cover[(near + 1) * (size_t)w + near + 1] < 96) return false;
  bool badge = cover[far * (size_t)w + far] + cover[(far - 1) * (size_t)w + far - 1] + cover[(far + 1) * (size_t)w + far + 1] < 96;
  uint32_t cut = badge ? w - (uint32_t)(w * RING_NOTCH + .5f) : w;
  for (uint32_t y = 0; y < h; y++)
    for (uint32_t x = 0; x < w; x++) {
      uint32_t dx = x < w - 1 - x ? x : w - 1 - x, dy = y < h - 1 - y ? y : h - 1 - y, d = dx < dy ? dx : dy;
      out[y * (size_t)w + x] = x >= cut && y >= cut ? 0 : side[d < half ? d : half - 1];
    }
  return true;
}

static void *tint_square(const uint8_t *cover, size_t len, void *picture, uint64_t color, uint32_t w, uint32_t h, void *more) {
  // Option<[r, g, b, a]>: a tag byte, then the colour.
  uint32_t rgb = (uint32_t)((color >> 8 & 0xff) << 16 | (color >> 16 & 0xff) << 8 | (color >> 24 & 0xff));
  if (picture || (color & 0xff) != 1 || !w || w > 1024 || h > 1024 || len != (size_t)w * h) return tint_original(cover, len, picture, color, w, h, more);
  for (size_t i = 0; w <= 96 && h <= 96 && i < sizeof BADGES / sizeof *BADGES; i++) {
    if (BADGES[i].from != rgb) continue;
    uint64_t to = BADGES[i].to;
    color = (color & ~0xffffff00ull) | (to >> 16 & 0xff) << 8 | (to >> 8 & 0xff) << 16 | (to & 0xff) << 24;
    // Discord keeps the coverage, so this draws on a copy.
    uint8_t square[96 * 96] = {0};
    uint32_t side = (uint32_t)(w * BADGE_FILL + .5f);
    if (side > h) side = h;
    for (uint32_t row = h - side; row < h; row++) memset(square + row * (size_t)w + (w - side), 255, side);
    return tint_original(square, len, picture, color, w, h, more);
  }
  // The rings around someone who is talking.
  uint8_t *ring = malloc(len);
  void *image = tint_original(ring && square_ring(ring, cover, w, h) ? ring : cover, len, picture, color, w, h, more);
  free(ring);
  return image;
}

static void *find(const struct ins *sig, size_t count) {
  // Sunbird is injected, so Discord is not always the first image.
  const struct mach_header_64 *header = NULL;
  for (uint32_t i = 0; i < _dyld_image_count() && !header; i++)
    if (_dyld_get_image_header(i)->filetype == MH_EXECUTE) header = (const void *)_dyld_get_image_header(i);
  if (!header) return NULL;
  size_t size = 0;
  uint32_t *code = (uint32_t *)getsectiondata(header, "__TEXT", "__text", &size), *found = NULL;
  for (size_t i = 0; code && i + count <= size / 4; i++) {
    size_t k = 0;
    while (k < count && (code[i + k] & sig[k].mask) == sig[k].value) k++;
    if (k < count) continue;
    if (found) return NULL; // not unique
    found = code + i;
  }
  return found;
}

#define SAY(level, text) api->log(api->context, level, (const uint8_t *)text, strlen(text))
static int32_t install(const struct api *api) {
  void *mask = find(MASK, sizeof MASK / sizeof *MASK);
  void *tint = find(TINT, sizeof TINT / sizeof *TINT);
  if (mask && api->hook(api->context, mask, (void *)mask_square, (void **)&mask_original) == 0) SAY(2, "square icons and avatars: on");
  else SAY(1, "square icons and avatars: this Discord build isn't known, left as they are");
  void *blob = find(BLOB, sizeof BLOB / sizeof *BLOB);
  if (blob && api->hook(api->context, blob, (void *)blob_square, (void **)&blob_original) == 0) SAY(2, "square home button and folders: on");
  else SAY(1, "square home button and folders: this Discord build isn't known, left as they are");
  if (tint && api->hook(api->context, tint, (void *)tint_square, (void **)&tint_original) == 0) SAY(2, "square presence badges and speaking rings: on");
  else SAY(1, "square presence badges and speaking rings: this Discord build isn't known, left as they are");
  return 0;
}

// Pictures are cut once and cached, so this runs before Discord draws any.
static bool installed;
__attribute__((visibility("default"))) int32_t sunbird_native_early(const struct api *api) { installed = true; return install(api); }
// Right after it is allowed, Discord is already drawing: a hook could be reached
// half made. Sunbird offers a restart then, and the early start does the work.
__attribute__((visibility("default"))) int32_t sunbird_native_init(const struct api *api) {
  if (!installed) SAY(2, "square icons start when Discord restarts");
  return 0;
}
__attribute__((visibility("default"))) void sunbird_native_unload(void) { installed = false; }
