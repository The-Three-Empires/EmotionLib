// ==========================================================================
// emotion_registry.h — Единый реестр библиотеки EmotionLib.
//
// Хранит и обслуживает:
//   - Каталог анимаций левого глаза  (встроенные из left_eye_anims.h + runtime)
//   - Каталог анимаций правого глаза (встроенные из right_eye_anims.h + runtime)
//   - Каталог анимаций эффектов      (встроенные из effect_anims.h + runtime)
//   - Карту эмоций ключ -> {L, R, FX}(встроенные из emotions_map.h + runtime)
//   - Колбэки кастомных C++ эффектов (CustomEffectFn)
// ==========================================================================
#pragma once
#include "emotion_types.h"

// Лимиты динамической регистрации (в RAM, сверх встроенных таблиц в Flash)
#ifndef EMOLIB_MAX_DYNAMIC_EYES
#define EMOLIB_MAX_DYNAMIC_EYES    32
#endif
#ifndef EMOLIB_MAX_DYNAMIC_EFFECTS
#define EMOLIB_MAX_DYNAMIC_EFFECTS 32
#endif
#ifndef EMOLIB_MAX_DYNAMIC_MAP
#define EMOLIB_MAX_DYNAMIC_MAP     32
#endif
#ifndef EMOLIB_MAX_EFFECT_CALLBACKS
#define EMOLIB_MAX_EFFECT_CALLBACKS 16
#endif

// ---- Счётчики и доступ к 3 пронумерованным каталогам анимаций -------------
int emoLeftEyeCount();
int emoRightEyeCount();
int emoEffectCount();

const EyeAnimDef*    emoLeftEyeAt(int index);
const EyeAnimDef*    emoRightEyeAt(int index);
const EffectAnimDef* emoEffectAt(int index);

// Поиск по номеру ID (O(1) для последовательных ID + безопасный фолбэк на #0)
const EyeAnimDef&    emoFindLeftEye(uint16_t id);
const EyeAnimDef&    emoFindRightEye(uint16_t id);
const EffectAnimDef& emoFindEffect(uint16_t id);

// ---- Доступ к карте эмоций (ключ -> одномерный массив { L, R, FX }) -------
int                  emoBuiltinCount();
int                  emoMapCount();
const EmotionRecord* emoMapAt(int index);
int                  emoFindByKey(const char* key);        // -1 если не найдено
int                  emoFindBuiltinByKey(const char* key); // поиск только среди встроенных
const EmotionRecord* emoGetByKey(const char* key);         // nullptr если не найдено

// ---- Динамическая регистрация в runtime (масштабирование без перепрошивки) -
bool emoRegisterLeftEye(const EyeAnimDef &def);
bool emoRegisterRightEye(const EyeAnimDef &def);
bool emoRegisterEffect(const EffectAnimDef &def);
bool emoRegisterEmotion(const EmotionRecord &rec);
bool emoRegisterEffectCallback(uint8_t glyphId, CustomEffectFn fn);
CustomEffectFn emoFindEffectCallback(uint8_t glyphId);

// ---- Композиция тройки { leftId, rightId, effectId } в рабочую позу -------
struct ResolvedEmotion {
  int16_t  pose[43];
  EmoCfg   cfg;
  uint16_t leftFlags;
  uint16_t rightFlags;
  uint16_t leftColor;
  uint16_t rightColor;
  uint16_t fxColor;
  uint16_t anims[EMOTION_TRACK_COUNT]; // { leftId, rightId, effectId }
};

void emoFillNeutralPose(int16_t outPose[43]);

void emoComposeTriplet(uint16_t leftEyeId,
                       uint16_t rightEyeId,
                       uint16_t effectId,
                       ResolvedEmotion &out);

inline void emoComposeArray(const uint16_t anims[EMOTION_TRACK_COUNT],
                            ResolvedEmotion &out) {
  emoComposeTriplet(anims[TRACK_LEFT_EYE],
                    anims[TRACK_RIGHT_EYE],
                    anims[TRACK_EFFECT],
                    out);
}
