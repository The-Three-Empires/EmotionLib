// ==========================================================================
// emotion_player.h — Универсальный проигрыватель эмоций EmotionPlayer.
//
// Как работает отрисовщик:
//   1) Получает ключ эмоции (playByKey("happy")) ИЛИ одномерный массив {L, R, FX}
//      (playAnims(anims) / playAnims(leftId, rightId, effectId)).
//   2) По ключу достаёт {L, R, FX} из emotions_map.h / EmotionRegistry.
//   3) Из 3 отдельных файлов берёт:
//        - левый глаз  -> emoFindLeftEye(L)
//        - правый глаз -> emoFindRightEye(R)
//        - эффект      -> emoFindEffect(FX)
//   4) Плавно интерполирует позу и цвет, рассчитывает моргание/саккады/движение
//      и вызывает модульные отрисовщики eye_renderer и effect_renderer.
// ==========================================================================
#pragma once
#include "emotion_types.h"
#include "emotion_registry.h"

extern const char* EMO_STATE_NAMES[4];
extern const char* EMO_STATE_RU[4];
extern const char* EMO_ANIM_NAMES[ANIM_COUNT];

class EmotionPlayer {
public:
  void begin();
  void update(float dt);
  void render(TFT_eSprite &s);

  // Воспроизведение по строковому ключу из emotions_map.h / EmotionRegistry
  bool playByKey(const char* key, bool instant = false);

  // Прямое воспроизведение по одномерному массиву { leftEyeId, rightEyeId, effectId }
  void playAnims(const uint16_t anims[EMOTION_TRACK_COUNT], bool instant = false);
  void playAnims(uint16_t leftEyeId, uint16_t rightEyeId, uint16_t effectId, bool instant = false);

  // Прямое применение уже собранной структуры (для кастомных/DrawScript эмоций)
  void applyResolved(const ResolvedEmotion &res, bool instant = false);

  void setState(RobotState st);
  bool playOneShotAnim(const char* name);

  RobotState state() const { return _state; }
  void speakBoost() { _speak_t = 0; }
  float speakAmp() const { return _speak_q8 / 256.0f; }
  void setMonochromeMode(bool mono) { _mono_mode = mono; }
  bool isMonochromeMode() const { return _mono_mode; }

  // Текущие активные номера анимаций { L, R, FX }
  void getActiveAnims(uint16_t out[EMOTION_TRACK_COUNT]) const {
    out[0] = _activeAnims[0];
    out[1] = _activeAnims[1];
    out[2] = _activeAnims[2];
  }

  // Помощники для DrawScript и внешних оверлеев
  void renderCustomEye(TFT_eSprite &s, int32_t ex, int32_t ey,
                       int32_t sxQ8, int32_t syQ8,
                       int16_t luY, int16_t luAngQ8, int16_t luBend,
                       int16_t llY, int16_t llAngQ8, int16_t llBend,
                       uint16_t col, bool isRight) const;

  void currentColors(uint16_t &cLeft, uint16_t &cRight, uint16_t &cFx) const;
  int32_t  faceCenterX() const;
  int32_t  faceCenterY() const;
  int16_t  gazeX() const { return _sc_cx; }
  int16_t  gazeY() const { return _sc_cy; }
  uint16_t currentBlinkQ8() const;
  uint32_t emotionTimeMs() const { return _emo_t; }
  uint32_t globalTimeMs() const  { return _tms; }

  // Низкоуровневый рендер слоёв (используется фасадом RobotFace для DrawScript)
  void renderBaseLayers(TFT_eSprite &s) const;
  void renderPostOverlays(TFT_eSprite &s) const;

protected:
  bool       _mono_mode = false;
  RobotState _state = ST_IDLE;
  uint32_t   _tms = 0;
  uint32_t   _emo_t = 0;
  uint32_t   _rnd = 0x9E3779B9u;

  uint16_t _activeAnims[EMOTION_TRACK_COUNT] = { 0, 0, 0 };

  int16_t  _pose[43]    = {};
  int16_t  _draw[43]    = {};
  uint8_t  _en_mode     = EN_EASE;
  uint16_t _en_k        = 256;
  uint16_t _en_t        = 0xFFFF;
  int16_t  _en_from[43] = {};
  int16_t  _en_to[43]   = {};
  int16_t  _en_a[43]    = {};
  int16_t  _en_o[43]    = {};

  // Независимые цвета и спец-флаги левого глаза, правого глаза и эффекта
  uint16_t _cFromL  = SBER_MAIN, _cToL  = SBER_MAIN;
  uint16_t _cFromR  = SBER_MAIN, _cToR  = SBER_MAIN;
  uint16_t _cFromFx = SBER_MAIN, _cToFx = SBER_MAIN;
  uint16_t _cW      = 256;
  uint16_t _flagsL  = EX_EYE_NONE;
  uint16_t _flagsR  = EX_EYE_NONE;

  // Мигание
  uint16_t _blink_t = 0xFFFF;
  uint16_t _blink_close = 90, _blink_open = 150, _blink_hold = 40;
  uint16_t _blink_peak = 256;
  bool     _blink_dbl = false;
  int32_t  _next_blink = 2500;

  // Саккады
  int16_t  _sc_cx = 0, _sc_cy = 0;
  int16_t  _sc_fx = 0, _sc_fy = 0;
  int16_t  _sc_tx = 0, _sc_ty = 0;
  uint16_t _sc_t = 0xFFFF;
  uint16_t _sc_dur = 200;
  int32_t  _next_sacc = 1500;
  uint8_t  _gaze = GZ_WANDER;
  uint8_t  _away_side = 0;

  // Движение и глитч
  uint8_t  _motion = MN_NONE;
  uint8_t  _mamt = 0, _mrate = 128;
  int32_t  _glitch_next = 300;
  int16_t  _glitch_dx = 0;
  int16_t  _glitch_slice = -1;
  uint16_t _glitch_hold = 0;

  // Речь и разовые анимации
  uint16_t _speak_q8 = 0;
  uint16_t _speak_t = 9999;
  int8_t   _anim = -1;
  uint16_t _anim_t = 0;
  int32_t  _next_auto_ms = 14000;

  uint8_t _cfg_blink = 2, _cfg_sacc = 3, _cfg_flags = 0;
  uint8_t _cfg_glyph = 0, _cfg_gn = 1;

  void     _entryStep();
  void     _idleStep(uint32_t ms);
  void     _startBlink(bool forced);
  uint32_t _rndNext();
  int16_t  _rndR(int16_t lo, int16_t hi);
};
