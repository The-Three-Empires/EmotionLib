// ==========================================================================
// eye_renderer.cpp — Субпиксельный Q4-отрисовщик глаз Сбера × Anki Cozmo.
//
// Отвечает за отрисовку ОДНОГО глаза (левого или правого) по параметрам
// EyeRenderParams:
//   1) Полностью заменяющие форму спец-шаблоны (EX_EYE_SPIRAL, EX_EYE_X,
//      EX_EYE_HEART, EX_EYE_CHEVRON / sneezeBurst).
//   2) Базовая форма капсулы/сквиркла с субпиксельным сглаживанием Q4 (1/16 px),
//      верхним/нижним веком (высота, наклон, параболический изгиб), глитч-срезом,
//      состоянием сомкнутых век, монохромным режимом и 3D-градиентом со свечением.
//   3) Наложенные поверх открытого глаза спец-эффекты (EX_EYE_STAR, EX_EYE_SCAN,
//      EX_EYE_COOL) и стеклянный блик Сбера (!EX_NO_GLINT).
// ==========================================================================
#include "eye_renderer.h"
#include "emotion_math.h"
#include <TFT_eSPI.h>

// Базовые половинные размеры эталонного глаза (при масштабе sxQ8 = syQ8 = 256 -> 60x80 px)
static constexpr int32_t BASE_EYE_HALF_W = 30;
static constexpr int32_t BASE_EYE_HALF_H = 40;

void emoRenderEye(TFT_eSprite &s, const EyeRenderParams &p) {
  // ------------------------------------------------------------------------
  // Блок 1. Расчёт итоговых половинных размеров глаза (hw, hh) из Q8-масштаба
  // с защитным минимумом 6 px, а также основного цвета и цвета мягкого ореола.
  // ------------------------------------------------------------------------
  int32_t hw = (BASE_EYE_HALF_W * p.sxQ8) >> 8;
  int32_t hh = (BASE_EYE_HALF_H * p.syQ8) >> 8;
  if (hw < 6) hw = 6;
  if (hh < 6) hh = 6;

  const uint16_t col   = p.color;
  // glow1 — затемнённый оттенок для мягкого свечения вокруг глаза (в монохроме отключён)
  const uint16_t glow1 = p.monoMode ? 0x0000 : emoMix565(0x0000, col, 58);

  // ------------------------------------------------------------------------
  // Блок 2. Спец-шаблон «Спираль» (EX_EYE_SPIRAL — эмоция dizzy).
  // Полностью заменяет обычную капсулу: рисует подложку свечения, чёрную очистку
  // и двухвитковую архимедову спираль (720°), вращающуюся в разные стороны для L/R.
  // ------------------------------------------------------------------------
  if (p.extraFlags & EX_EYE_SPIRAL) {
    int rMax = min<int>(hw, hh);
    int baseA = (int)((p.tms / 4) % 360) * (p.isRight ? -1 : 1);
    if (!p.monoMode) s.fillCircle(p.ex, p.ey, rMax + 2, glow1);
    s.fillCircle(p.ex, p.ey, rMax, 0x0000);
    // Шаг 3° по двум полным оборотам: радиус плавно растёт от 0 до rMax,
    // внешний виток (> 360°) подсвечивается более ярким оттенком col.
    for (int a = 0; a <= 720; a += 3) {
      int r = (a * rMax) / 720;
      int px = p.ex + (int)((emoCosDeg(baseA + a) * r) >> 14);
      int py = p.ey + (int)((emoSinDeg(baseA + a) * r) >> 14);
      s.fillCircle(px, py, 3, (a > 360) ? emoLift565(col, 95) : col);
    }
    return;
  }

  // ------------------------------------------------------------------------
  // Блок 3. Спец-шаблон «Крестик X» (EX_EYE_X — эмоция dead).
  // Полностью заменяет капсулу: рисует две перекрещенные толстые линии со
  // скруглёнными концами и необязательной подложкой свечения glow1.
  // ------------------------------------------------------------------------
  if (p.extraFlags & EX_EYE_X) {
    int r = max<int>(8, min<int>(hw, hh) - 4);
    if (!p.monoMode) {
      emoDrawThickLine(s, p.ex - r, p.ey - r, p.ex + r, p.ey + r, 6, glow1);
      emoDrawThickLine(s, p.ex + r, p.ey - r, p.ex - r, p.ey + r, 6, glow1);
    }
    emoDrawThickLine(s, p.ex - r, p.ey - r, p.ex + r, p.ey + r, 4, col);
    emoDrawThickLine(s, p.ex + r, p.ey - r, p.ex - r, p.ey + r, 4, col);
    return;
  }

  // ------------------------------------------------------------------------
  // Блок 4. Спец-шаблон «Сердце Сбера» (EX_EYE_HEART — эмоция love).
  // Полностью заменяет капсулу: строит пульсирующее сердце по неявной формуле
  // (nx^2 + ny^2 - 1)^3 - nx^2 * ny^3 <= 0 с вертикальным градиентом,
  // зеркальным бликом в левой верхней доле и сглаживанием внешнего края.
  // ------------------------------------------------------------------------
  if (p.extraFlags & EX_EYE_HEART) {
    // Лёгкая синусоидальная пульсация размера сердца по глобальному времени tms
    int pulse = (emoIsinT8((uint8_t)((p.tms * 24) >> 8)) * 5) >> 14;
    int hr = max<int>(12, min<int>(hw, hh) + pulse);
    uint16_t hiCol  = emoLift565(col, 110);
    uint16_t botCol = emoScale565(col, 200);
    float invHr = 1.25f / (float)hr;
    for (int dy = -hr; dy <= hr; dy++) {
      // Перевод координаты Y в нормализованное пространство (ось вверх, лёгкий сдвиг центра)
      float ny = -(float)(dy - hr / 8) * invHr;
      // Построчный вертикальный градиент: светлее сверху, темнее снизу
      uint16_t rowC = (dy < -hr / 3) ? emoLift565(col, 60)
                    : (dy > hr / 3)  ? botCol : col;
      for (int dx = -hr; dx <= hr; dx++) {
        float nx = (float)dx * invHr;
        float a = nx * nx + ny * ny - 1.0f;
        float f = a * a * a - nx * nx * ny * ny * ny;
        if (f <= 0.0f) {
          // Внутри контура сердца + круглый блик в верхней левой части
          uint16_t pc = rowC;
          if (!p.monoMode && (nx + 0.35f) * (nx + 0.35f) + (ny - 0.35f) * (ny - 0.35f) < 0.09f) {
            pc = hiCol;
          }
          s.drawPixel(p.ex + dx, p.ey + dy, pc);
        } else if (!p.monoMode && f < 0.16f) {
          // Мягкий антиалиасинг внешней границы сердца (переход от rowC к чёрному)
          uint16_t w = (uint16_t)((1.0f - f / 0.16f) * 240.0f);
          s.drawPixel(p.ex + dx, p.ey + dy, emoMix565(0x0000, rowC, w));
        }
      }
    }
    return;
  }

  // ------------------------------------------------------------------------
  // Блок 5. Спец-шаблон «Весёлые арки > <» (EX_EYE_CHEVRON или пик чиха).
  // Полностью заменяет капсулу: рисует уголок, направленный остриём к центру
  // лица (зеркально для левого и правого глаза), в три слоя: ореол, тело и ядро.
  // ------------------------------------------------------------------------
  if ((p.extraFlags & EX_EYE_CHEVRON) || p.sneezeBurst) {
    int w = max<int>(12, hw - 4);
    int h = max<int>(12, hh / 2 + 4);
    // xOuter — внешний край арки, xApex — остриё, смотрящее к переносице
    int xOuter = p.isRight ? (p.ex + w) : (p.ex - w);
    int xApex  = p.isRight ? (p.ex - w) : (p.ex + w);
    if (!p.monoMode) {
      emoDrawThickLine(s, xOuter, p.ey - h, xApex, p.ey, 6, glow1);
      emoDrawThickLine(s, xApex, p.ey, xOuter, p.ey + h, 6, glow1);
    }
    emoDrawThickLine(s, xOuter, p.ey - h, xApex, p.ey, 4, col);
    emoDrawThickLine(s, xApex, p.ey, xOuter, p.ey + h, 4, col);
    if (!p.monoMode) {
      emoDrawThickLine(s, xOuter, p.ey - h, xApex, p.ey, 2, emoLift565(col, 95));
      emoDrawThickLine(s, xApex, p.ey, xOuter, p.ey + h, 2, emoLift565(col, 95));
    }
    return;
  }

  // ------------------------------------------------------------------------
  // Блок 6. Подготовка параметров основной формы глаза (капсула/сквиркл).
  // Расчёт радиуса скругления углов, чтение высот/наклонов/изгибов верхнего
  // и нижнего века (с учётом наклона головы headAngQ8), палитры 3D-затенения,
  // перевод параметров век в фиксированную точку Q4 (1 пиксель = 16 ед.)
  // и расчёт параллакса взгляда для объёмного ядра и блика.
  // ------------------------------------------------------------------------
  const int16_t *eye = p.eyePose;
  int32_t rad = max<int32_t>(8, (min<int32_t>(hw, hh) * 62) / 100);

  // Параметры верхнего (lu*) и нижнего (ll*) века из массива позы EP_*
  int32_t luY = eye[EP_LU_Y];
  int32_t luA = (eye[EP_LU_ANG] + p.headAngQ8) >> 8;
  int32_t luB = eye[EP_LU_BEND];
  int32_t llY = eye[EP_LL_Y];
  int32_t llA = (eye[EP_LL_ANG] + p.headAngQ8) >> 8;
  int32_t llB = eye[EP_LL_BEND];

  // Палитра вертикального градиента и внутреннего светлого ядра
  uint16_t colTop  = p.monoMode ? col : emoLift565(col, 62);
  uint16_t colBot  = p.monoMode ? col : emoScale565(col, 188);
  uint16_t coreCol = p.monoMode ? col : emoLift565(col, 42);

  // Перевод закрытия (cover*), наклона (tilt*) и дугообразного изгиба (arch*) в Q4
  int32_t coverUQ4 = ((hh * 2) * luY) >> 4;
  int32_t coverLQ4 = ((hh * 2) * llY) >> 4;
  int32_t tiltUQ4  = ((luA * hw) << 4) / 55;
  int32_t tiltLQ4  = ((llA * hw) << 4) / 55;
  int32_t archUQ4  = (luB > 12) ? ((hh * luB) >> 5) : 0;
  int32_t archLQ4  = (llB > 12) ? ((hh * llB) >> 5) : 0;

  // Смещение внутреннего светлого ядра и блика вслед за саккадами взгляда (±6 px)
  int32_t paraX = constrain(p.gazeX >> 10, -6, 6);
  int32_t paraY = constrain(p.gazeY >> 10, -6, 6);

  // Вертикальные границы реально видимой части глаза (нужны для наложения оверлеев)
  int32_t visMinY = 9999, visMaxY = -9999;
  // Квадрат горизонтального радиуса светящегося ядра (68% от полуширины глаза)
  const int32_t invCoreRx2 = max<int32_t>(1, ((hw * 68) / 100) * ((hw * 68) / 100));

  // ------------------------------------------------------------------------
  // Блок 7. Постолбцовая отрисовка глаза (dx от -hw до +hw).
  // Каждый вертикальный столбец рассчитывается в субпиксельной точности Q4:
  // вычисляется закругление углов, положение обоих век, возможный глитч-срез,
  // сглаженные края и внутренний 3D-градиент со светлым ядром.
  // ------------------------------------------------------------------------
  for (int32_t dx = -hw; dx <= hw; dx++) {
    int32_t adx = abs(dx);

    // Блок 7.1. Скругление углов капсулы/сквиркла через целочисленный sqrt
    int32_t cornerCutQ4 = 0;
    if (adx > hw - rad) {
      int32_t cx = adx - (hw - rad);
      int32_t sq = max<int32_t>(0, rad * rad - cx * cx);
      int32_t dyQ4 = (rad << 4) - (int32_t)emoIsqrt32((uint32_t)(sq << 8));
      cornerCutQ4 = max<int32_t>(0, dyQ4);
    }

    // Базовые верхняя и нижняя границы капсулы в столбце dx (Q4)
    int32_t baseTopQ4 = ((p.ey - hh) << 4) + cornerCutQ4;
    int32_t baseBotQ4 = ((p.ey + hh) << 4) - cornerCutQ4;

    // Блок 7.2. Кривая верхнего века: опускание + наклон + параболическая дуга bowU
    int32_t yLidUQ4 = baseTopQ4;
    if (luY > 2 || archUQ4 > 0) {
      int32_t n = (dx * 256) / max<int32_t>(1, hw);
      int32_t bowU = ((256 * 256 - n * n) * archUQ4) >> 16;
      yLidUQ4 = ((p.ey - hh) << 4) + coverUQ4 - (tiltUQ4 * dx) / max<int32_t>(1, hw) - bowU;
    }

    // Блок 7.3. Кривая нижнего века: подъём + наклон + параболическая дуга улыбки bowL
    int32_t yLidLQ4 = baseBotQ4;
    if (llY > 2 || archLQ4 > 0) {
      int32_t n = (dx * 256) / max<int32_t>(1, hw);
      int32_t bowL = ((256 * 256 - n * n) * archLQ4) >> 16;
      yLidLQ4 = ((p.ey + hh) << 4) - coverLQ4 - (tiltLQ4 * dx) / max<int32_t>(1, hw) - bowL;
    }

    // Блок 7.4. Экранная координата X столбца и горизонтальный глитч-срез (system_error)
    int32_t px = p.ex + dx;
    if (p.glitchSlice >= 0 && abs(p.ey - p.glitchSlice) < 28) {
      px += p.glitchDx / 2;
    }

    // Блок 7.5. Полностью сомкнутые веки (моргание, подмигивание, сон).
    // Если нижнее веко поднялось выше верхнего (yLidLQ4 <= yLidUQ4), вместо просвета
    // рисуем тонкую светящуюся линию закрытого глаза по средней высоте midY:
    // толщина плавно сужается к самым краям (adx близко к hw), плюс ореол glow1.
    if (yLidLQ4 <= yLidUQ4) {
      if (adx <= hw - 2) {
        int32_t midQ4 = (yLidUQ4 + yLidLQ4) / 2;
        int32_t midY  = midQ4 >> 4;
        int32_t tip   = min<int32_t>(3, hw - adx);
        int32_t halfT = (tip >= 3) ? 2 : 1;
        if (!p.monoMode) s.drawPixel(px, midY - halfT - 1, glow1);
        s.drawFastVLine(px, midY - halfT, halfT * 2 + 1, col);
        if (!p.monoMode) s.drawPixel(px, midY + halfT + 1, glow1);
      }
      continue;
    }

    // Блок 7.6. Отсечение видимого просвета границами капсулы.
    // Если после пересечения с закруглённой рамкой просвет схлопнулся (y1Q4 <= y0Q4),
    // оставляем минимальную полоску высотой 3 px (кроме 2 крайних пикселей).
    int32_t y0Q4 = max<int32_t>(baseTopQ4, yLidUQ4);
    int32_t y1Q4 = min<int32_t>(baseBotQ4, yLidLQ4);
    if (y1Q4 <= y0Q4) {
      if (adx <= hw - 2) {
        int32_t midY = ((y0Q4 + y1Q4) / 2) >> 4;
        s.drawFastVLine(px, midY - 1, 3, col);
      }
      continue;
    }

    // Целочисленные верхняя/нижняя границы столбца и обновление общих границ глаза
    int32_t y0 = y0Q4 >> 4;
    int32_t y1 = y1Q4 >> 4;
    if (y0 < visMinY) visMinY = y0;
    if (y1 > visMaxY) visMaxY = y1;

    // Блок 7.7. Быстрая ветка монохромного режима (OLED/LCD 1-бит):
    // без ореола и AA, Q4 округляется к ближайшему целому пикселю (+8 / -8).
    if (p.monoMode) {
      int32_t my0 = (y0Q4 + 8) >> 4;
      int32_t my1 = (y1Q4 - 8) >> 4;
      if (my1 >= my0) s.drawFastVLine(px, my0, my1 - my0 + 1, col);
      continue;
    }

    // Блок 7.8. Субпиксельное сглаживание (Q4 AA) и ореол на верхней/нижней кромке.
    // Дробная часть (y0Q4 & 15, y1Q4 & 15) задаёт долю покрытия граничного пикселя.
    int32_t hSpan = max<int32_t>(1, y1 - y0);
    uint16_t covTop = (uint16_t)((16 - (y0Q4 & 15)) * 16);
    uint16_t covBot = (uint16_t)((y1Q4 & 15) * 16);
    if (covBot == 0) covBot = 16;

    s.drawPixel(px, y0 - 1, glow1);
    s.drawPixel(px, y0, emoMix565(glow1, colTop, covTop));
    s.drawPixel(px, y1, emoMix565(glow1, colBot, covBot));
    s.drawPixel(px, y1 + 1, glow1);

    // Блок 7.9. Заливка внутренней части столбца:
    // вертикальный градиент colTop -> colBot и эллиптическое светящееся ядро,
    // смещённое на (paraX, paraY) для эффекта объёмной линзы при движении взгляда.
    int32_t midY = (y0 + y1) / 2 + paraY;
    int32_t coreRy = max<int32_t>(4, (hSpan * 36) / 100);
    int32_t invCoreRy2 = max<int32_t>(1, coreRy * coreRy);
    int32_t dxCore = dx - paraX;
    int32_t rxTerm = (dxCore * dxCore * 256) / invCoreRx2;

    for (int32_t py = y0 + 1; py < y1; py++) {
      uint16_t wGrad = (uint16_t)(((py - y0) * 256) / hSpan);
      uint16_t pc = emoMix565(colTop, colBot, wGrad);
      // Если столбец попадает в горизонтальную ось ядра и глаз не слишком узкий —
      // подмешиваем более светлый coreCol внутри эллипса (ell < 256).
      if (rxTerm < 256 && hSpan > 14) {
        int32_t dyCore = py - midY;
        int32_t ell = rxTerm + (dyCore * dyCore * 256) / invCoreRy2;
        if (ell < 256) {
          uint16_t cw = (uint16_t)(((256 - ell) * 200) >> 8);
          pc = emoMix565(pc, coreCol, cw);
        }
      }
      s.drawPixel(px, py, pc);
    }
  }

  // Если глаз полностью закрыт во всех столбцах — оверлеи и блик не рисуем
  if (visMaxY <= visMinY) return;

  // ------------------------------------------------------------------------
  // Блок 8. Оверлей «Внутренняя 4-лучевая искра» (EX_EYE_STAR — excited / idea).
  // Рисуется поверх открытого глаза (при высоте > 20 px) с пульсацией и параллаксом.
  // ------------------------------------------------------------------------
  if ((p.extraFlags & EX_EYE_STAR) && (visMaxY - visMinY > 20)) {
    int32_t cy = (visMinY + visMaxY) / 2;
    int32_t pulseR = 10 + ((emoIsinT8((uint8_t)((p.tms * 26) >> 8)) * 3) >> 14);
    emoDrawSparkle4(s, p.ex + paraX / 2, cy + paraY / 2, pulseR, emoLift565(col, 155));
  }

  // ------------------------------------------------------------------------
  // Блок 9. Оверлей «Биометрический скан-луч» (EX_EYE_SCAN — loading/suspicious/curious).
  // Двухпиксельная яркая полоса, циклически бегущая сверху вниз внутри видимого глаза.
  // ------------------------------------------------------------------------
  if ((p.extraFlags & EX_EYE_SCAN) && (visMaxY - visMinY > 14)) {
    int32_t span = max<int32_t>(4, (visMaxY - visMinY) - 8);
    int32_t syPos = visMinY + 4 + (int32_t)((p.tms / 16) % (uint32_t)span);
    s.drawFastHLine(p.ex - hw / 2, syPos, hw, emoLift565(col, 150));
    s.drawFastHLine(p.ex - hw / 3, syPos + 1, (hw * 2) / 3, emoLift565(col, 95));
  }

  // ------------------------------------------------------------------------
  // Блок 10. Оверлей «Диагональный блик уверенности» (EX_EYE_COOL — cool / proud).
  // Двойная наклонная световая полоса, плавно пробегающая по глазу слева направо.
  // ------------------------------------------------------------------------
  if ((p.extraFlags & EX_EYE_COOL) && (visMaxY - visMinY > 14)) {
    int32_t sh = (int32_t)((p.tms / 18) % (uint32_t)(hw * 2 + 24)) - hw - 12;
    int32_t x0 = p.ex + sh;
    int32_t x1 = x0 - 10;
    if (x0 > p.ex - hw + 6 && x1 < p.ex + hw - 6) {
      s.drawLine(x0, visMinY + 3, x1, visMaxY - 3, emoLift565(col, 170));
      s.drawLine(x0 + 2, visMinY + 3, x1 + 2, visMaxY - 3, emoLift565(col, 115));
    }
  }

  // ------------------------------------------------------------------------
  // Блок 11. Фирменный стеклянный блик Сбера (отключается флагом EX_NO_GLINT).
  // Маленький яркий круг в верхней левой четверти открытого глаза, слегка
  // смещается вслед за взглядом (параллакс paraX/3, paraY/3).
  // ------------------------------------------------------------------------
  if (!(p.extraFlags & EX_NO_GLINT) && (visMaxY - visMinY > 22)) {
    int32_t gx = p.ex - hw / 3 + paraX / 3;
    int32_t gy = visMinY + max<int32_t>(7, (visMaxY - visMinY) / 4) + paraY / 3;
    int32_t gr = max<int32_t>(2, min<int32_t>(hw, (visMaxY - visMinY) / 2) / 5);
    s.fillCircle(gx, gy, gr, emoLift565(col, 165));
  }
}
