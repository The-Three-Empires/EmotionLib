// ==========================================================================
// effect_renderer.cpp — Отрисовщик эффектов, глифов, речи и состояний.
// ==========================================================================
#include "effect_renderer.h"
#include "emotion_math.h"
#include "emotion_registry.h"
#include <TFT_eSPI.h>

void emoRenderGlyph(TFT_eSprite &s, uint8_t glyphId, uint8_t glyphCount,
                    uint32_t tms, uint32_t emoMs,
                    uint16_t ce, bool monoMode) {
  if (glyphId == GL_NONE) return;

  // Сначала проверяем зарегистрированные пользовательские C++ эффекты
  CustomEffectFn customFn = emoFindEffectCallback(glyphId);
  if (customFn) {
    customFn(s, tms, emoMs, ce, monoMode);
    return;
  }

  uint32_t t  = tms;
  uint16_t hi = emoLift565(ce, 110);

  switch (glyphId) {
    case GL_TEARS: { // Слезинки (crying / laughing)
      int n = min<int>(2, (int)glyphCount);
      for (int i = 0; i < n; i++) {
        int16_t x = (i == 0) ? 62 : 178;
        uint32_t p = (t + (uint32_t)i * 650) % 1300;
        int y = 212 + (int)((p * 68) / 1300);
        s.fillTriangle(x, y - 8, x - 4, y, x + 4, y, ce);
        s.fillCircle(x, y + 2, 4, ce);
        if (!monoMode) s.fillCircle(x - 1, y + 1, 1, hi);
      }
      break;
    }
    case GL_HEART: { // Всплывающее сердечко (grateful)
      int hy = 52 - (int)((t / 24) % 22);
      emoDrawMiniHeart(s, 120, hy, 7, ce);
      break;
    }
    case GL_LOADING: { // Кольцо загрузки (loading)
      int cx = 120, cy = 46, rad = 14;
      int head = (int)((t / 70) % 8);
      for (int i = 0; i < 8; i++) {
        int a = i * 45;
        int px = cx + (int)((emoCosDeg(a) * rad) >> 14);
        int py = cy + (int)((emoSinDeg(a) * rad) >> 14);
        int dist = (head - i + 8) % 8;
        uint16_t c = (dist == 0) ? hi : (dist < 3 ? ce : emoScale565(ce, 75));
        s.fillCircle(px, py, (dist == 0) ? 3 : 2, c);
      }
      break;
    }
    case GL_BATTERY: { // Индикатор разряда (low_battery)
      if (((t / 450) & 1) == 0) {
        int bx = 98, by = 36;
        s.drawRoundRect(bx, by, 44, 20, 4, ce);
        s.fillRect(bx + 44, by + 5, 4, 10, ce);
        s.fillRect(bx + 4, by + 4, 8, 12, ce);
      }
      break;
    }
    case GL_SWEAT: { // Капля волнения
      int px = 206;
      int py = 48 + (int)((t / 22) % 24);
      s.fillTriangle(px, py - 10, px - 5, py, px + 5, py, ce);
      s.fillCircle(px, py + 2, 5, ce);
      if (!monoMode) s.fillCircle(px - 1, py + 1, 1, hi);
      break;
    }
    case GL_HEAT: { // Волны жара (hot)
      for (int i = 0; i < 3; i++) {
        int bx = 84 + i * 36;
        int y0 = 56 - (int)(((t / 22) + i * 18) % 24);
        emoDrawQuadCurve(s, bx - 3, y0 + 14, bx + 4, y0 + 7, bx - 3, y0, 2, ce, 10, true);
      }
      break;
    }
    case GL_COLD_SPARK: { // Искринки холода (cold)
      for (int i = 0; i < 4; i++) {
        int fx = 36 + i * 56;
        int fy = (int)((t / 20 + i * 70) % 270) + 20;
        emoDrawSparkle4(s, fx, fy, 4, ce);
      }
      break;
    }
    case GL_SNEEZE: { // Частицы чиха (sneezing)
      if ((emoMs % 2600) >= 1400 && (emoMs % 2600) < 1900) {
        for (int i = 0; i < 5; i++) {
          int px = 120 + (i - 2) * 18;
          int py = 240 + (i & 1) * 12;
          s.fillCircle(px, py, 3, ce);
        }
      }
      break;
    }
    case GL_NOTE_SING:
    case GL_NOTE_DANCE: { // Нота (singing / dancing)
      int nx = 194;
      int ny = 64 - (int)((t / 20) % 28);
      s.fillCircle(nx, ny, 4, ce);
      s.drawFastVLine(nx + 3, ny - 14, 14, ce);
      s.drawFastVLine(nx + 4, ny - 14, 14, ce);
      s.fillTriangle(nx + 4, ny - 14, nx + 12, ny - 10, nx + 4, ny - 7, ce);
      break;
    }
    case GL_ZEN_HALO: { // Светящееся кольцо дзен (meditating)
      int hy = 46 + ((emoIsinT8((uint8_t)((t / 24) & 255)) * 5) >> 14);
      s.drawEllipse(120, hy, 40, 8, ce);
      s.drawEllipse(120, hy, 39, 7, hi);
      break;
    }
    case GL_DIZZY_ORBIT: { // Орбита точек над головой (dizzy)
      for (int i = 0; i < 3; i++) {
        int a = (int)((t / 5 + i * 120) % 360);
        int sx = 120 + (int)((emoCosDeg(a) * 52) >> 14);
        int sy = 48  + (int)((emoSinDeg(a) * 12) >> 14);
        s.fillCircle(sx, sy, 3, (i == 0) ? hi : ce);
      }
      break;
    }
    case GL_IDEA_STAR: { // Сияющая звезда-озарение (idea)
      int lx = 120, ly = 44;
      int pulse = (emoIsinT8((uint8_t)((t / 14) & 255)) * 3) >> 14;
      if (!monoMode) s.fillCircle(lx, ly, 14 + pulse, emoMix565(0x0000, ce, 65));
      emoDrawSparkle4(s, lx, ly, 13 + pulse, ce);
      break;
    }
    case GL_EXCLAMATION: { // «!» (surprised / shocked)
      int ex = 202, ey = 46;
      s.fillRoundRect(ex - 3, ey - 14, 6, 18, 3, ce);
      s.fillCircle(ex, ey + 11, 3, ce);
      break;
    }
    case GL_QUESTION: { // «?» (confused)
      int qx = 42, qy = 42;
      emoDrawQuadCurve(s, qx - 7, qy - 6, qx - 5, qy - 16, qx + 4, qy - 14, 2, ce, 12, false);
      emoDrawQuadCurve(s, qx + 4, qy - 14, qx + 11, qy - 10, qx + 1, qy, 2, ce, 12, false);
      s.fillRoundRect(qx - 2, qy, 4, 7, 2, ce);
      s.fillCircle(qx, qy + 12, 2, ce);
      break;
    }
    case GL_THINK_DOTS: { // 3 точки раздумья (thinking)
      int phase = (int)((t / 300) % 3);
      for (int i = 0; i < 3; i++) {
        s.fillCircle(180 + i * 12, 54 - i * 8, (i == phase) ? 4 : 3, (i == phase) ? hi : ce);
      }
      break;
    }
    case GL_ZZZ: { // Плавные Zzz (sleepy / dreaming)
      for (int i = 0; i < 2; i++) {
        int zy = 62 - (int)(((t / 28) + i * 28) % 38);
        int zx = 186 + i * 16;
        int sz = (i == 1) ? 7 : 5;
        emoDrawThickLine(s, zx - sz, zy - sz, zx + sz, zy - sz, 1, ce);
        emoDrawThickLine(s, zx + sz, zy - sz, zx - sz, zy + sz, 1, ce);
        emoDrawThickLine(s, zx - sz, zy + sz, zx + sz, zy + sz, 1, ce);
      }
      break;
    }
    case GL_ERROR_TRI: { // Треугольник сбоя (system_error)
      int tx = 120, ty = 46;
      s.drawTriangle(tx, ty - 14, tx - 16, ty + 12, tx + 16, ty + 12, ce);
      s.fillRect(tx - 1, ty - 4, 3, 9, ce);
      s.fillCircle(tx, ty + 8, 2, ce);
      break;
    }
    case GL_BROKEN_HEART: { // Надломленное сердце (breakup)
      int cx = 120, cy = 48;
      emoDrawMiniHeart(s, cx, cy, 12, ce);
      s.drawLine(cx, cy - 8, cx - 3, cy, 0x0000);
      s.drawLine(cx - 3, cy, cx + 3, cy + 5, 0x0000);
      s.drawLine(cx + 3, cy + 5, cx, cy + 12, 0x0000);
      break;
    }
    default:
      break;
  }
}

void emoRenderVoiceBar(TFT_eSprite &s, int32_t ccx, int32_t ccy,
                       uint16_t speakQ8, uint32_t tms,
                       uint16_t ce, bool monoMode) {
  if (speakQ8 < 20) return;
  int32_t baseY = min<int32_t>(286, ccy + 82);
  uint16_t hi = emoLift565(ce, 90);
  uint16_t gl = monoMode ? 0x0000 : emoMix565(0x0000, ce, 75);
  for (int i = -2; i <= 2; i++) {
    int32_t wave = abs(emoIsinT8((uint8_t)(((tms * 24) >> 7) + (i + 2) * 42)));
    int32_t amp  = 4 + (((speakQ8 * (10 + (2 - abs(i)) * 4)) * (128 + (wave >> 8))) >> 15);
    amp = constrain(amp, 4, 24);
    int32_t bx = ccx + i * 14 - 3;
    int32_t by = baseY - amp / 2;
    if (!monoMode) s.fillRoundRect(bx - 1, by - 1, 8, amp + 2, 4, gl);
    s.fillRoundRect(bx, by, 6, amp, 3, (abs(i) == 0) ? hi : ce);
  }
}

void emoRenderStateOverlay(TFT_eSprite &s, RobotState state,
                           uint32_t tms, uint16_t ce) {
  if (state == ST_LISTEN) {
    int r = 8 + (int)((tms / 16) % 12);
    s.drawCircle(120, 22, r, emoMix565(0x0000, ce, 120));
    s.fillCircle(120, 22, 4, ce);
  } else if (state == ST_THINK) {
    int phase = (int)((tms / 260) % 3);
    for (int i = 0; i < 3; i++) {
      s.fillCircle(104 + i * 16, 20, (i == phase) ? 4 : 2,
                   (i == phase) ? emoLift565(ce, 110) : ce);
    }
  }
}
