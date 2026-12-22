// ==========================================================================
// emotion_math.h — Быстрые таблицы тригонометрии, RGB565-смешивание и
// базовые примитивы отрисовки для EmotionLib (без float в горячих циклах).
// ==========================================================================
#pragma once
#include <Arduino.h>
#include <stdint.h>

class TFT_eSprite;

extern const int16_t EMO_COS_DEG[360];
extern const int16_t EMO_SIN_DEG[360];
extern const int16_t EMO_SIN_T8[256];

static inline int32_t emoIsinT8(uint8_t p) { return EMO_SIN_T8[p]; }
static inline int32_t emoIcosT8(uint8_t p) { return EMO_SIN_T8[(uint8_t)(p + 64)]; }

static inline int32_t emoSinDeg(int32_t deg) {
  deg %= 360;
  if (deg < 0) deg += 360;
  return EMO_SIN_DEG[deg];
}

static inline int32_t emoCosDeg(int32_t deg) {
  deg %= 360;
  if (deg < 0) deg += 360;
  return EMO_COS_DEG[deg];
}

static inline int32_t emoEaseQ12(int32_t tQ12) {
  if (tQ12 <= 0) return 0;
  if (tQ12 >= 4096) return 4096;
  int32_t u = tQ12 >> 2;
  int32_t r = (u * u * (3072 - (u << 1))) >> 18;
  return r > 4096 ? 4096 : r;
}

static inline int32_t emoLerpQ(int32_t a, int32_t b, int32_t wQ12) {
  return a + (((b - a) * wQ12) >> 12);
}

static inline uint16_t emoMix565(uint16_t a, uint16_t b, uint16_t w) {
  if (w == 0) return a;
  if (w >= 256) return b;
  uint32_t iw = 256 - w;
  uint32_t r  = (((a >> 11) & 31) * iw + ((b >> 11) & 31) * w) >> 8;
  uint32_t g  = (((a >> 5)  & 63) * iw + ((b >> 5)  & 63) * w) >> 8;
  uint32_t bl = ((a & 31) * iw + (b & 31) * w) >> 8;
  return (uint16_t)((r << 11) | (g << 5) | bl);
}

static inline uint16_t emoScale565(uint16_t c, uint16_t w) {
  return emoMix565(0x0000, c, w);
}

static inline uint16_t emoLift565(uint16_t c, uint16_t w) {
  return emoMix565(c, 0xFFFF, w);
}

static inline uint16_t emoIsqrt32(uint32_t x) {
  uint32_t r = 0, bit = 1u << 30;
  while (bit > x) bit >>= 2;
  while (bit) {
    if (x >= r + bit) { x -= r + bit; r = (r >> 1) + bit; }
    else              { r >>= 1; }
    bit >>= 2;
  }
  return (uint16_t)r;
}

// Общие векторные хелперы отрисовки (используются eye_renderer и effect_renderer)
void emoDrawThickLine(TFT_eSprite &s, int x0, int y0, int x1, int y1, int r, uint16_t col);
void emoDrawQuadCurve(TFT_eSprite &s, int x0, int y0, int cx, int cy,
                      int x1, int y1, int r, uint16_t col,
                      int steps = 28, bool taper = false);
void emoDrawMiniHeart(TFT_eSprite &s, int x, int y, int r, uint16_t col);
void emoDrawSparkle4(TFT_eSprite &s, int x, int y, int r, uint16_t col);
