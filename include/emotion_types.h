// ==========================================================================
// emotion_types.h — Базовые типы, перечисления и палитра библиотеки EmotionLib.
//
// Архитектура библиотеки:
//   1) left_eye_anims.h  — пронумерованные анимации ЛЕВОГО глаза  (ID: 0, 1, 2...)
//   2) right_eye_anims.h — пронумерованные анимации ПРАВОГО глаза (ID: 0, 1, 2...)
//   3) effect_anims.h    — пронумерованные анимации ЭФФЕКТОВ      (ID: 0, 1, 2...)
//   4) emotions_map.h    — словарь эмоций: ключ (имя) -> массив { L, R, FX }
// ==========================================================================
#pragma once
#include <Arduino.h>
#include <stdint.h>

class TFT_eSprite;

// ---- Состояния робота и разовые анимации ----------------------------------
enum RobotState : uint8_t {
  ST_IDLE = 0,
  ST_LISTEN,
  ST_THINK,
  ST_SPEAK
};

#define ANIM_COUNT 5

// ---- Индексы одномерного массива анимаций эмоции { L, R, FX } -------------
enum EmotionTrackSlot : uint8_t {
  TRACK_LEFT_EYE      = 0, // ID анимации из left_eye_anims.h
  TRACK_RIGHT_EYE     = 1, // ID анимации из right_eye_anims.h
  TRACK_EFFECT        = 2, // ID анимации из effect_anims.h
  EMOTION_TRACK_COUNT = 3
};

// ---- Внутренние 43 параметра позы (Q8 = значение * 256) -------------------
enum : uint8_t {
  P_CX = 0, P_CY, P_SX, P_SY, P_ANG,
  EYE_L = 5,
  EYE_R = 24
};

enum : uint8_t {
  EP_CX = 0, EP_CY, EP_SX, EP_SY, EP_ANG,
  EP_RLI_X = 5, EP_RLI_Y,
  EP_RLO_X, EP_RLO_Y,
  EP_RUI_X, EP_RUI_Y,
  EP_RUO_X, EP_RUO_Y,
  EP_LU_Y = 13, EP_LU_ANG, EP_LU_BEND,
  EP_LL_Y, EP_LL_ANG, EP_LL_BEND
};

// ---- Спец-режимы отрисовки глаза (независимые для левого и правого!) ------
enum EyeExtraFlag : uint16_t {
  EX_EYE_NONE    = 0x0000,
  EX_EYE_STAR    = 0x0004, // яркий 4-лучевой блик-искра (excited / idea)
  EX_EYE_HEART   = 0x0008, // светящееся сердце (love)
  EX_EYE_SPIRAL  = 0x0010, // вращающаяся спираль (dizzy)
  EX_EYE_X       = 0x0020, // скруглённый крестик X (dead)
  EX_NO_GLINT    = 0x0200, // без зеркального блика на тусклых/прикрытых глазах
  EX_EYE_CHEVRON = 0x0800, // изогнутые весёлые арки > < (laughing / sneeze)
  EX_EYE_COOL    = 0x1000, // скользящий диагональный блик (cool / proud)
  EX_EYE_SCAN    = 0x2000  // биометрический горизонтальный скан-луч
};

// ---- Хореография движения (входит в описание эффекта) ---------------------
enum MotionKind : uint8_t {
  MN_NONE = 0, MN_SWAY, MN_BOB, MN_TREMBLE, MN_FLOAT, MN_PULSE, MN_CHEW,
  MN_SING, MN_SNEEZE, MN_YAWN, MN_DRINK, MN_GLITCH, MN_DANCE, MN_WINK,
  MN_LAUGH, MN_PANT, MN_SHAKE, MN_HOP,
  MN_ORBIT,   // 18: круговой прокрут глаз 360° (успешная оплата Сбера)
  MN_FIGURE8, // 19: плавная широкая восьмёрка (∞)
  MN_NOD      // 20: выразительный кивок
};

// ---- Характер взгляда (саккады) -------------------------------------------
enum GazeKind : uint8_t {
  GZ_CENTER = 0, GZ_WANDER, GZ_DOWN, GZ_UP, GZ_AWAY, GZ_SIDEL, GZ_SIDER,
  GZ_FIX
};

// ---- Тип входа при переключении эмоции ------------------------------------
enum EntryKind : uint8_t {
  EN_EASE = 0, EN_POP, EN_SNAP, EN_MELT, EN_RISE
};

// ---- Флаги поведения эффекта ----------------------------------------------
enum EffectFlag : uint8_t {
  FX_FLAG_NONE         = 0x00,
  FX_FLAG_SLEEPY_BLINK = 0x01, // мягкое неполное моргание (sleepy)
  FX_FLAG_COLD_SHIVER  = 0x02  // горизонтальная активная дрожь холода (cold)
};

// ---- Встроенные номера визуальных глифов (эффектов поверх глаз) -----------
enum GlyphKind : uint8_t {
  GL_NONE         = 0,
  GL_TEARS        = 1,  // слезинки (crying / laughing)
  GL_HEART        = 2,  // всплывающее мини-сердечко (grateful)
  GL_LOADING      = 3,  // вращающееся кольцо загрузки (loading)
  GL_BATTERY      = 4,  // мигающий индикатор разряда (low_battery)
  GL_SWEAT        = 6,  // капля волнения (fear / guilty / nervous / thirsty)
  GL_HEAT         = 7,  // волны жара (hot)
  GL_COLD_SPARK   = 8,  // искринки холода (cold)
  GL_SNEEZE       = 10, // частицы чиха (sneezing)
  GL_NOTE_SING    = 11, // музыкальная нота (singing)
  GL_NOTE_DANCE   = 12, // музыкальная нота (dancing)
  GL_ZEN_HALO     = 13, // кольцо дзен (meditating)
  GL_DIZZY_ORBIT  = 14, // орбита точек над головой (dizzy)
  GL_IDEA_STAR    = 15, // звезда-озарение (idea)
  GL_EXCLAMATION  = 16, // знак «!» (surprised / shocked)
  GL_QUESTION     = 17, // знак «?» (confused)
  GL_THINK_DOTS   = 18, // 3 точки раздумья (thinking)
  GL_ZZZ          = 19, // плавные Zzz (sleepy / dreaming)
  GL_ERROR_TRI    = 20, // треугольник сбоя (system_error)
  GL_BROKEN_HEART = 22  // надломленное сердце (breakup)
};

// ---- Фирменная зелёная палитра Сбера (RGB565) -----------------------------
static constexpr uint16_t SBER_MAIN   = 0x1F4B; // rgb(24, 234, 88)
static constexpr uint16_t SBER_BRIGHT = 0x3FCE; // rgb(56, 248, 112)
static constexpr uint16_t SBER_LIME   = 0x6788; // rgb(96, 240, 64)
static constexpr uint16_t SBER_MINT   = 0x1ED0; // rgb(24, 218, 128)
static constexpr uint16_t SBER_DIM    = 0x1549; // rgb(16, 168, 72)

// ---- Совместимая структура конфигурации поведения эмоции ------------------
struct EmoCfg {
  uint8_t  entry;
  uint16_t k;
  uint8_t  blink;
  uint8_t  sacc;
  uint8_t  gaze;
  uint8_t  motion;
  uint8_t  mamt;
  uint8_t  mrate;
  uint8_t  glyph;
  uint8_t  gn;
  uint8_t  flags;
};

// ==========================================================================
// 1. Описание пронумерованной анимации одного глаза (left_eye_anims / right_eye_anims)
// ==========================================================================
struct EyeAnimDef {
  uint16_t    id;      // Номер анимации глаза (0, 1, 2, ...)
  const char* name;    // Читаемое имя пресета глаза
  int16_t     cx;      // Смещение глаза по X (Q8, 0 = по умолчанию)
  int16_t     cy;      // Смещение глаза по Y (Q8, 0 = по умолчанию)
  int16_t     sx;      // Масштаб по X (Q8, 256 = 100%)
  int16_t     sy;      // Масштаб по Y (Q8, 256 = 100%)
  int16_t     luY;     // Верхнее веко: высота закрытия (0..256)
  int16_t     luAng;   // Верхнее веко: наклон (Q8)
  int16_t     luBend;  // Верхнее веко: изгиб дуги (0..256)
  int16_t     llY;     // Нижнее веко: высота закрытия (0..256)
  int16_t     llAng;   // Нижнее веко: наклон (Q8)
  int16_t     llBend;  // Нижнее веко: изгиб дуги (0..256)
  uint16_t    flags;   // Спец-флаги глаза (EX_EYE_HEART, EX_EYE_SPIRAL и т.д.)
  uint16_t    color;   // Собственный цвет RGB565 (0 = наследовать цвет эффекта)
};

// ==========================================================================
// 2. Описание пронумерованной анимации эффекта (effect_anims)
// ==========================================================================
struct EffectAnimDef {
  uint16_t    id;         // Номер эффекта (0, 1, 2, ...)
  const char* name;       // Читаемое имя эффекта
  uint8_t     glyph;      // Номер глифа (GlyphKind или кастомный ID 32..255)
  uint8_t     glyphCount; // Кол-во элементов/частиц глифа
  uint8_t     motion;     // Хореография движения лица (MotionKind)
  uint8_t     motionAmt;  // Амплитуда движения
  uint8_t     motionRate; // Скорость движения
  uint8_t     gaze;       // Поведение взгляда (GazeKind)
  uint8_t     entry;      // Кривая входа (EntryKind)
  uint16_t    entrySpeed; // Длительность входа (Q8, 256 = 1.0x)
  uint8_t     blinkRate;  // Частота моргания (0 = не моргает)
  uint8_t     saccRate;   // Частота саккад (0 = статичный взгляд)
  int16_t     headY;      // Базовое смещение лица по Y (Q8)
  int16_t     headAng;    // Базовый наклон головы (Q8)
  uint8_t     flags;      // Флаги EffectFlag (FX_FLAG_SLEEPY_BLINK | FX_FLAG_COLD_SHIVER)
  uint16_t    color;      // Основной цвет эмоции RGB565
};

// ==========================================================================
// 3. Запись в карте эмоций (emotions_map): Ключ -> одномерный массив {L, R, FX}
// ==========================================================================
struct EmotionRecord {
  const char* key;                        // Уникальный ключ эмоции (напр. "happy")
  const char* ruName;                     // Русское название (OSD / WebUI / ИИ)
  const char* trName;                     // Транслит
  const char* tags;                       // Ключевые слова для чат-бота (через запятую)
  uint16_t    anims[EMOTION_TRACK_COUNT]; // { leftEyeId, rightEyeId, effectId }
};

// Пользовательский C++ колбэк для отрисовки кастомного эффекта по номеру глифа
typedef void (*CustomEffectFn)(TFT_eSprite &s, uint32_t tms, uint32_t emoMs,
                               uint16_t color, bool mono);
