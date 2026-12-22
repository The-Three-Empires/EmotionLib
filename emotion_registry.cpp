// ==========================================================================
// emotion_registry.cpp — Реализация единого реестра библиотеки EmotionLib.
// Единственное место компиляции таблиц left_eye_anims.h, right_eye_anims.h,
// effect_anims.h и emotions_map.h (без дублирования во Flash).
// ==========================================================================
#include "emotion_registry.h"
#include "left_eye_anims.h"
#include "right_eye_anims.h"
#include "effect_anims.h"
#include "emotions_map.h"
#include <string.h>
#include <strings.h>

namespace {

EyeAnimDef    s_dynLeft[EMOLIB_MAX_DYNAMIC_EYES];
int           s_dynLeftCount = 0;

EyeAnimDef    s_dynRight[EMOLIB_MAX_DYNAMIC_EYES];
int           s_dynRightCount = 0;

EffectAnimDef s_dynEffects[EMOLIB_MAX_DYNAMIC_EFFECTS];
int           s_dynEffectCount = 0;

EmotionRecord s_dynMap[EMOLIB_MAX_DYNAMIC_MAP];
int           s_dynMapCount = 0;

struct EffectCbSlot {
  uint8_t        glyphId;
  CustomEffectFn fn;
};
EffectCbSlot  s_effectCbs[EMOLIB_MAX_EFFECT_CALLBACKS];
int           s_effectCbCount = 0;

} // namespace

// ---------------- Каталог левого глаза -------------------------------------
int emoLeftEyeCount() {
  return LEFT_EYE_ANIM_COUNT + s_dynLeftCount;
}

const EyeAnimDef* emoLeftEyeAt(int index) {
  if (index >= 0 && index < LEFT_EYE_ANIM_COUNT) return &LEFT_EYE_ANIMS[index];
  int di = index - LEFT_EYE_ANIM_COUNT;
  if (di >= 0 && di < s_dynLeftCount) return &s_dynLeft[di];
  return nullptr;
}

const EyeAnimDef& emoFindLeftEye(uint16_t id) {
  // Быстрый путь O(1) при последовательной нумерации
  if (id < (uint16_t)LEFT_EYE_ANIM_COUNT && LEFT_EYE_ANIMS[id].id == id) {
    return LEFT_EYE_ANIMS[id];
  }
  for (int i = 0; i < LEFT_EYE_ANIM_COUNT; i++) {
    if (LEFT_EYE_ANIMS[i].id == id) return LEFT_EYE_ANIMS[i];
  }
  for (int i = 0; i < s_dynLeftCount; i++) {
    if (s_dynLeft[i].id == id) return s_dynLeft[i];
  }
  return LEFT_EYE_ANIMS[0];
}

// ---------------- Каталог правого глаза ------------------------------------
int emoRightEyeCount() {
  return RIGHT_EYE_ANIM_COUNT + s_dynRightCount;
}

const EyeAnimDef* emoRightEyeAt(int index) {
  if (index >= 0 && index < RIGHT_EYE_ANIM_COUNT) return &RIGHT_EYE_ANIMS[index];
  int di = index - RIGHT_EYE_ANIM_COUNT;
  if (di >= 0 && di < s_dynRightCount) return &s_dynRight[di];
  return nullptr;
}

const EyeAnimDef& emoFindRightEye(uint16_t id) {
  if (id < (uint16_t)RIGHT_EYE_ANIM_COUNT && RIGHT_EYE_ANIMS[id].id == id) {
    return RIGHT_EYE_ANIMS[id];
  }
  for (int i = 0; i < RIGHT_EYE_ANIM_COUNT; i++) {
    if (RIGHT_EYE_ANIMS[i].id == id) return RIGHT_EYE_ANIMS[i];
  }
  for (int i = 0; i < s_dynRightCount; i++) {
    if (s_dynRight[i].id == id) return s_dynRight[i];
  }
  return RIGHT_EYE_ANIMS[0];
}

// ---------------- Каталог эффектов -----------------------------------------
int emoEffectCount() {
  return EFFECT_ANIM_COUNT + s_dynEffectCount;
}

const EffectAnimDef* emoEffectAt(int index) {
  if (index >= 0 && index < EFFECT_ANIM_COUNT) return &EFFECT_ANIMS[index];
  int di = index - EFFECT_ANIM_COUNT;
  if (di >= 0 && di < s_dynEffectCount) return &s_dynEffects[di];
  return nullptr;
}

const EffectAnimDef& emoFindEffect(uint16_t id) {
  if (id < (uint16_t)EFFECT_ANIM_COUNT && EFFECT_ANIMS[id].id == id) {
    return EFFECT_ANIMS[id];
  }
  for (int i = 0; i < EFFECT_ANIM_COUNT; i++) {
    if (EFFECT_ANIMS[i].id == id) return EFFECT_ANIMS[i];
  }
  for (int i = 0; i < s_dynEffectCount; i++) {
    if (s_dynEffects[i].id == id) return s_dynEffects[i];
  }
  return EFFECT_ANIMS[0];
}

// ---------------- Карта эмоций (ключ -> {L, R, FX}) ------------------------
int emoBuiltinCount() {
  return EMOTION_MAP_COUNT;
}

int emoMapCount() {
  return EMOTION_MAP_COUNT + s_dynMapCount;
}

const EmotionRecord* emoMapAt(int index) {
  if (index >= 0 && index < EMOTION_MAP_COUNT) return &EMOTION_MAP[index];
  int di = index - EMOTION_MAP_COUNT;
  if (di >= 0 && di < s_dynMapCount) return &s_dynMap[di];
  return nullptr;
}

int emoFindBuiltinByKey(const char* key) {
  if (!key || !*key) return -1;
  for (int i = 0; i < EMOTION_MAP_COUNT; i++) {
    if (strcasecmp(key, EMOTION_MAP[i].key) == 0) return i;
  }
  return -1;
}

int emoFindByKey(const char* key) {
  if (!key || !*key) return -1;
  int bi = emoFindBuiltinByKey(key);
  if (bi >= 0) return bi;
  for (int i = 0; i < s_dynMapCount; i++) {
    if (s_dynMap[i].key && strcasecmp(key, s_dynMap[i].key) == 0) {
      return EMOTION_MAP_COUNT + i;
    }
  }
  return -1;
}

const EmotionRecord* emoGetByKey(const char* key) {
  int idx = emoFindByKey(key);
  return (idx >= 0) ? emoMapAt(idx) : nullptr;
}

// ---------------- Динамическая регистрация ---------------------------------
bool emoRegisterLeftEye(const EyeAnimDef &def) {
  for (int i = 0; i < s_dynLeftCount; i++) {
    if (s_dynLeft[i].id == def.id) { s_dynLeft[i] = def; return true; }
  }
  if (s_dynLeftCount >= EMOLIB_MAX_DYNAMIC_EYES) return false;
  s_dynLeft[s_dynLeftCount++] = def;
  return true;
}

bool emoRegisterRightEye(const EyeAnimDef &def) {
  for (int i = 0; i < s_dynRightCount; i++) {
    if (s_dynRight[i].id == def.id) { s_dynRight[i] = def; return true; }
  }
  if (s_dynRightCount >= EMOLIB_MAX_DYNAMIC_EYES) return false;
  s_dynRight[s_dynRightCount++] = def;
  return true;
}

bool emoRegisterEffect(const EffectAnimDef &def) {
  for (int i = 0; i < s_dynEffectCount; i++) {
    if (s_dynEffects[i].id == def.id) { s_dynEffects[i] = def; return true; }
  }
  if (s_dynEffectCount >= EMOLIB_MAX_DYNAMIC_EFFECTS) return false;
  s_dynEffects[s_dynEffectCount++] = def;
  return true;
}

bool emoRegisterEmotion(const EmotionRecord &rec) {
  if (!rec.key || !*rec.key) return false;
  for (int i = 0; i < s_dynMapCount; i++) {
    if (s_dynMap[i].key && strcasecmp(s_dynMap[i].key, rec.key) == 0) {
      s_dynMap[i] = rec;
      return true;
    }
  }
  if (s_dynMapCount >= EMOLIB_MAX_DYNAMIC_MAP) return false;
  s_dynMap[s_dynMapCount++] = rec;
  return true;
}

bool emoRegisterEffectCallback(uint8_t glyphId, CustomEffectFn fn) {
  if (glyphId == 0 || !fn) return false;
  for (int i = 0; i < s_effectCbCount; i++) {
    if (s_effectCbs[i].glyphId == glyphId) { s_effectCbs[i].fn = fn; return true; }
  }
  if (s_effectCbCount >= EMOLIB_MAX_EFFECT_CALLBACKS) return false;
  s_effectCbs[s_effectCbCount++] = { glyphId, fn };
  return true;
}

CustomEffectFn emoFindEffectCallback(uint8_t glyphId) {
  for (int i = 0; i < s_effectCbCount; i++) {
    if (s_effectCbs[i].glyphId == glyphId) return s_effectCbs[i].fn;
  }
  return nullptr;
}

// ---------------- Сборка позы из одномерной тройки {L, R, FX} --------------
static void writeEyeTrack(int16_t *dstEye, const EyeAnimDef &e) {
  dstEye[EP_CX]      = e.cx;
  dstEye[EP_CY]      = e.cy;
  dstEye[EP_SX]      = e.sx;
  dstEye[EP_SY]      = e.sy;
  dstEye[EP_ANG]     = 0;
  dstEye[EP_RLI_X]   = 128; dstEye[EP_RLI_Y] = 128;
  dstEye[EP_RLO_X]   = 128; dstEye[EP_RLO_Y] = 128;
  dstEye[EP_RUI_X]   = 128; dstEye[EP_RUI_Y] = 128;
  dstEye[EP_RUO_X]   = 128; dstEye[EP_RUO_Y] = 128;
  dstEye[EP_LU_Y]    = e.luY;
  dstEye[EP_LU_ANG]  = e.luAng;
  dstEye[EP_LU_BEND] = e.luBend;
  dstEye[EP_LL_Y]    = e.llY;
  dstEye[EP_LL_ANG]  = e.llAng;
  dstEye[EP_LL_BEND] = e.llBend;
}

void emoFillNeutralPose(int16_t outPose[43]) {
  outPose[P_CX]  = 0;
  outPose[P_CY]  = 0;
  outPose[P_SX]  = 256;
  outPose[P_SY]  = 256;
  outPose[P_ANG] = 0;
  writeEyeTrack(&outPose[EYE_L], LEFT_EYE_ANIMS[0]);
  writeEyeTrack(&outPose[EYE_R], RIGHT_EYE_ANIMS[0]);
}

void emoComposeTriplet(uint16_t leftEyeId,
                       uint16_t rightEyeId,
                       uint16_t effectId,
                       ResolvedEmotion &out) {
  const EyeAnimDef    &L  = emoFindLeftEye(leftEyeId);
  const EyeAnimDef    &R  = emoFindRightEye(rightEyeId);
  const EffectAnimDef &FX = emoFindEffect(effectId);

  out.pose[P_CX]  = 0;
  out.pose[P_CY]  = FX.headY;
  out.pose[P_SX]  = 256;
  out.pose[P_SY]  = 256;
  out.pose[P_ANG] = FX.headAng;

  writeEyeTrack(&out.pose[EYE_L], L);
  writeEyeTrack(&out.pose[EYE_R], R);

  out.cfg.entry  = FX.entry;
  out.cfg.k      = FX.entrySpeed ? FX.entrySpeed : 256;
  out.cfg.blink  = FX.blinkRate;
  out.cfg.sacc   = FX.saccRate;
  out.cfg.gaze   = FX.gaze;
  out.cfg.motion = FX.motion;
  out.cfg.mamt   = FX.motionAmt;
  out.cfg.mrate  = FX.motionRate;
  out.cfg.glyph  = FX.glyph;
  out.cfg.gn     = FX.glyphCount;
  out.cfg.flags  = FX.flags;

  out.leftFlags  = L.flags;
  out.rightFlags = R.flags;

  uint16_t baseCol = FX.color ? FX.color : SBER_MAIN;
  out.fxColor    = baseCol;
  out.leftColor  = L.color ? L.color : baseCol;
  out.rightColor = R.color ? R.color : baseCol;

  out.anims[TRACK_LEFT_EYE]  = L.id;
  out.anims[TRACK_RIGHT_EYE] = R.id;
  out.anims[TRACK_EFFECT]    = FX.id;
}
