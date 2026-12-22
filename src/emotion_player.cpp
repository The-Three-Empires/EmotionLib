// ==========================================================================
// emotion_player.cpp — Ядро воспроизведения эмоций библиотеки EmotionLib.
// Не содержит хардкодных таблиц эмоций: работает строго с 3 пронумерованными
// треками { leftEyeId, rightEyeId, effectId } через EmotionRegistry.
// ==========================================================================
#include "emotion_player.h"
#include "emotion_math.h"
#include "eye_renderer.h"
#include "effect_renderer.h"
#include <TFT_eSPI.h>
#include <string.h>
#include <strings.h>

const char* EMO_STATE_NAMES[4]        = { "IDLE", "LISTEN", "THINK", "SPEAK" };
const char* EMO_STATE_RU[4]           = { "ОЖИДАНИЕ", "СЛУШАЮ", "ДУМАЮ", "ГОВОРЮ" };
const char* EMO_ANIM_NAMES[ANIM_COUNT] = {
  "look_around", "double_blink", "v_scan", "h_scan", "pulse"
};

static constexpr uint16_t ANIM_DUR[ANIM_COUNT] = { 2000, 900, 1400, 1200, 1200 };
static constexpr int32_t  SCREEN_W        = 240;
static constexpr int32_t  SCREEN_H        = 320;
static constexpr int32_t  BASE_EYE_Y      = 154;
static constexpr int32_t  BASE_EYE_DX     = 47;
static constexpr int32_t  BASE_EYE_HALF_W = 30;
static constexpr int32_t  BASE_EYE_HALF_H = 40;
static constexpr int32_t  EYE_EDGE_MARGIN = 6;
static constexpr int32_t  EYE_MIN_GAP     = 12;

uint32_t EmotionPlayer::_rndNext() {
  uint32_t x = _rnd;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  return _rnd = (x ? x : 0xA3C59AC3u);
}

int16_t EmotionPlayer::_rndR(int16_t lo, int16_t hi) {
  if (hi <= lo) return lo;
  return lo + (int16_t)(_rndNext() % (uint32_t)(hi - lo + 1));
}

void EmotionPlayer::begin() {
  _tms = 0;
  _emo_t = 0;
  _state = ST_IDLE;
  _rnd = 0x9E3779B9u ^ (uint32_t)micros();
  playAnims(0, 0, 0, true);
  _next_blink   = _rndR(1800, 3500);
  _next_sacc    = _rndR(900, 2200);
  _next_auto_ms = _rndR(10000, 22000);
}

bool EmotionPlayer::playByKey(const char* key, bool instant) {
  const EmotionRecord* rec = emoGetByKey(key);
  if (!rec) return false;
  playAnims(rec->anims, instant);
  return true;
}

void EmotionPlayer::playAnims(const uint16_t anims[EMOTION_TRACK_COUNT], bool instant) {
  playAnims(anims[TRACK_LEFT_EYE], anims[TRACK_RIGHT_EYE], anims[TRACK_EFFECT], instant);
}

void EmotionPlayer::playAnims(uint16_t leftEyeId, uint16_t rightEyeId,
                              uint16_t effectId, bool instant) {
  ResolvedEmotion res;
  emoComposeTriplet(leftEyeId, rightEyeId, effectId, res);
  applyResolved(res, instant);
}

void EmotionPlayer::applyResolved(const ResolvedEmotion &res, bool instant) {
  uint16_t curL, curR, curFx;
  currentColors(curL, curR, curFx);

  _emo_t = 0;
  _activeAnims[0] = res.anims[0];
  _activeAnims[1] = res.anims[1];
  _activeAnims[2] = res.anims[2];

  const EmoCfg &c = res.cfg;
  _cfg_blink = c.blink;
  _cfg_sacc  = c.sacc;
  _cfg_flags = c.flags;
  _cfg_glyph = c.glyph;
  _cfg_gn    = c.gn;
  _gaze      = c.gaze;
  _motion    = c.motion;
  _mamt      = c.mamt;
  _mrate     = c.mrate;
  _en_mode   = c.entry;
  _en_k      = c.k ? c.k : 256;

  _flagsL = res.leftFlags;
  _flagsR = res.rightFlags;

  _cFromL  = instant ? res.leftColor  : curL;
  _cToL    = res.leftColor;
  _cFromR  = instant ? res.rightColor : curR;
  _cToR    = res.rightColor;
  _cFromFx = instant ? res.fxColor    : curFx;
  _cToFx   = res.fxColor;
  _cW      = instant ? 256 : 0;

  if (instant) {
    memcpy(_pose, res.pose, sizeof(_pose));
    memcpy(_en_to, res.pose, sizeof(_pose));
    _en_t = 0xFFFF;
  } else {
    memcpy(_en_from, _pose, sizeof(_pose));
    memcpy(_en_to, res.pose, sizeof(_pose));
    _en_t = 0;

    if (_en_mode == EN_POP) {
      memcpy(_en_a, _en_from, sizeof(_pose));
      memcpy(_en_o, _en_to, sizeof(_pose));
      _en_a[P_SX] = (int16_t)((_en_from[P_SX] * 292) >> 8);
      _en_a[P_SY] = (int16_t)((_en_from[P_SY] * 220) >> 8);
      _en_a[P_CY] = (int16_t)(_en_from[P_CY] + 1100);
      _en_o[P_SX] = (int16_t)((_en_to[P_SX] * 284) >> 8);
      _en_o[P_SY] = (int16_t)((_en_to[P_SY] * 284) >> 8);
    } else if (_en_mode == EN_SNAP) {
      memcpy(_en_o, _en_to, sizeof(_pose));
      for (int i = 0; i < 43; i++) {
        int32_t d = (int32_t)_en_to[i] - _en_from[i];
        int32_t v = _en_to[i] + ((d * 64) >> 8);
        _en_o[i] = (int16_t)constrain(v, -30000, 30000);
      }
    } else if (_en_mode == EN_RISE) {
      memcpy(_en_o, _en_to, sizeof(_pose));
      _en_o[P_CY] = (int16_t)(_en_to[P_CY] - 1400);
      _en_o[P_SY] = (int16_t)((_en_to[P_SY] * 278) >> 8);
    }
  }

  _away_side = (_rndNext() & 1) ? 1 : 0;
  _sc_t      = 0xFFFF;
  _next_sacc = _rndR(350, 1000);
}

void EmotionPlayer::setState(RobotState st) {
  _state = st;
  if (st == ST_SPEAK) _speak_t = 0;
}

bool EmotionPlayer::playOneShotAnim(const char* name) {
  if (!name || !*name) return false;
  if (strcasecmp(name, "orbit") == 0) {
    _anim = 0;
    _anim_t = 0;
    return true;
  }
  for (int i = 0; i < ANIM_COUNT; i++) {
    if (strcasecmp(name, EMO_ANIM_NAMES[i]) == 0) {
      _anim = i;
      _anim_t = 0;
      if (i == 1) _startBlink(true);
      return true;
    }
  }
  return false;
}

void EmotionPlayer::currentColors(uint16_t &cLeft, uint16_t &cRight, uint16_t &cFx) const {
  if (_mono_mode) {
    cLeft = cRight = cFx = 0xFFFF;
    return;
  }
  cLeft  = emoMix565(_cFromL,  _cToL,  _cW);
  cRight = emoMix565(_cFromR,  _cToR,  _cW);
  cFx    = emoMix565(_cFromFx, _cToFx, _cW);
}

int32_t EmotionPlayer::faceCenterX() const {
  return SCREEN_W / 2 + (_draw[P_CX] >> 8) + _glitch_dx;
}

int32_t EmotionPlayer::faceCenterY() const {
  return BASE_EYE_Y + (_draw[P_CY] >> 8);
}

uint16_t EmotionPlayer::currentBlinkQ8() const {
  if (_blink_t == 0xFFFF) return 0;
  uint32_t b = 0;
  if (_blink_t < _blink_close) {
    b = (_blink_t * _blink_peak) / max<uint16_t>(1, _blink_close);
  } else if (_blink_t < _blink_close + _blink_hold) {
    b = _blink_peak;
  } else {
    uint32_t t2 = _blink_t - _blink_close - _blink_hold;
    b = (_blink_open > t2) ? ((_blink_open - t2) * _blink_peak) / max<uint16_t>(1, _blink_open) : 0;
  }
  return (uint16_t)min<uint32_t>(256, b);
}

void EmotionPlayer::_startBlink(bool forced) {
  if (!forced && _cfg_blink == 0) return;
  _blink_t     = 0;
  _blink_close = _rndR(62, 92);
  _blink_hold  = _rndR(24, 48);
  _blink_open  = _rndR(110, 155);
  _blink_peak  = (_cfg_flags & FX_FLAG_SLEEPY_BLINK) ? 214 : 256;
  _blink_dbl   = forced || ((_rndNext() % 6) == 0);
}

void EmotionPlayer::_entryStep() {
  if (_en_t == 0xFFFF) return;
  uint32_t t = _en_t;
  uint32_t k = _en_k;
  int32_t  w = 4096;
  const int16_t *A = _en_from;
  const int16_t *B = _en_to;
  bool done = false;

  if (_en_mode == EN_EASE) {
    uint32_t dur = (320 * k) >> 8;
    if (t >= dur) done = true;
    else w = emoEaseQ12((int32_t)((t * 4096) / max<uint32_t>(1, dur)));
  } else if (_en_mode == EN_POP) {
    uint32_t d1 = (80 * k) >> 8, d2 = (220 * k) >> 8, d3 = (380 * k) >> 8;
    if (t < d1) {
      A = _en_from; B = _en_a;
      w = emoEaseQ12((int32_t)((t * 4096) / max<uint32_t>(1, d1)));
    } else if (t < d2) {
      A = _en_a; B = _en_o;
      w = emoEaseQ12((int32_t)(((t - d1) * 4096) / max<uint32_t>(1, d2 - d1)));
    } else if (t < d3) {
      A = _en_o; B = _en_to;
      w = emoEaseQ12((int32_t)(((t - d2) * 4096) / max<uint32_t>(1, d3 - d2)));
    } else done = true;
  } else if (_en_mode == EN_SNAP) {
    uint32_t d1 = (130 * k) >> 8, d2 = (280 * k) >> 8;
    if (t < d1) {
      A = _en_from; B = _en_o;
      w = emoEaseQ12((int32_t)((t * 4096) / max<uint32_t>(1, d1)));
    } else if (t < d2) {
      A = _en_o; B = _en_to;
      w = emoEaseQ12((int32_t)(((t - d1) * 4096) / max<uint32_t>(1, d2 - d1)));
    } else done = true;
  } else if (_en_mode == EN_MELT) {
    uint32_t dur = (480 * k) >> 8;
    if (t >= dur) done = true;
    else w = emoEaseQ12((int32_t)((t * 4096) / max<uint32_t>(1, dur)));
  } else { // EN_RISE
    uint32_t d1 = (200 * k) >> 8, d2 = (360 * k) >> 8;
    if (t < d1) {
      A = _en_from; B = _en_o;
      w = emoEaseQ12((int32_t)((t * 4096) / max<uint32_t>(1, d1)));
    } else if (t < d2) {
      A = _en_o; B = _en_to;
      w = emoEaseQ12((int32_t)(((t - d1) * 4096) / max<uint32_t>(1, d2 - d1)));
    } else done = true;
  }

  if (done) {
    memcpy(_pose, _en_to, sizeof(_pose));
    _en_t = 0xFFFF;
    return;
  }

  for (int i = 0; i < 43; i++) _pose[i] = (int16_t)emoLerpQ(A[i], B[i], w);
}

void EmotionPlayer::_idleStep(uint32_t ms) {
  // 1. Мигание
  if (_blink_t != 0xFFFF) {
    _blink_t = (uint16_t)min<uint32_t>(60000, _blink_t + ms);
    uint32_t tot = _blink_close + _blink_hold + _blink_open;
    if (_blink_t >= tot) {
      if (_blink_dbl) {
        _blink_dbl = false;
        _blink_t = 0;
        _blink_close = 68; _blink_hold = 22; _blink_open = 104;
      } else {
        _blink_t = 0xFFFF;
      }
    }
  } else if (_cfg_blink > 0) {
    _next_blink -= (int32_t)ms;
    if (_next_blink <= 0) {
      _startBlink(false);
      int32_t base = 4000 - (int32_t)_cfg_blink * 340;
      if (base < 900) base = 900;
      _next_blink = _rndR((int16_t)(base / 2), (int16_t)(base * 3 / 2));
    }
  }

  // 2. Саккады
  if (_sc_t != 0xFFFF) {
    _sc_t = (uint16_t)min<uint32_t>(60000, _sc_t + ms);
    if (_sc_t >= _sc_dur) {
      _sc_cx = _sc_tx; _sc_cy = _sc_ty;
      _sc_t = 0xFFFF;
    } else {
      int32_t w = emoEaseQ12((int32_t)((uint32_t)_sc_t * 4096 / max<uint16_t>(1, _sc_dur)));
      _sc_cx = (int16_t)emoLerpQ(_sc_fx, _sc_tx, w);
      _sc_cy = (int16_t)emoLerpQ(_sc_fy, _sc_ty, w);
    }
  } else {
    _next_sacc -= (int32_t)ms;
    if (_next_sacc <= 0) {
      _sc_fx = _sc_cx; _sc_fy = _sc_cy;
      int16_t tx = 0, ty = 0;
      switch (_gaze) {
        case GZ_CENTER: tx = _rndR(-1600, 1600);  ty = _rndR(-1100, 1100); break;
        case GZ_WANDER: tx = _rndR(-5800, 5800);  ty = _rndR(-4200, 4200); break;
        case GZ_DOWN:   tx = _rndR(-3200, 3200);  ty = _rndR(2400, 4800);  break;
        case GZ_UP:     tx = _rndR(-3200, 3200);  ty = _rndR(-4800, -2200);break;
        case GZ_AWAY:   tx = _away_side ? 5800 : -5800; ty = _rndR(-1800, 1800); break;
        case GZ_SIDEL:  tx = _rndR(-6400, -3200); ty = _rndR(-1500, 1500); break;
        case GZ_SIDER:  tx = _rndR(3200, 6400);   ty = _rndR(-1500, 1500); break;
        case GZ_FIX:    tx = 0; ty = 0; break;
      }
      _sc_tx = tx; _sc_ty = ty;
      _sc_t = 0;
      _sc_dur = _rndR(170, 320);
      int32_t sb = 2900 - (int32_t)_cfg_sacc * 240;
      if (sb < 550) sb = 550;
      _next_sacc = _rndR((int16_t)(sb / 2), (int16_t)(sb * 3 / 2));
    }
  }

  // 3. Глитч
  if (_motion == MN_GLITCH) {
    if (_glitch_hold > 0) {
      _glitch_hold = (_glitch_hold > ms) ? (uint16_t)(_glitch_hold - ms) : 0;
      if (_glitch_hold == 0) { _glitch_dx = 0; _glitch_slice = -1; }
    } else {
      _glitch_next -= (int32_t)ms;
      if (_glitch_next <= 0) {
        _glitch_dx    = _rndR(-20, 20);
        _glitch_slice = _rndR(60, 250);
        _glitch_hold  = _rndR(45, 115);
        _glitch_next  = _rndR(160, 440);
      }
    }
  } else {
    _glitch_dx = 0; _glitch_slice = -1; _glitch_hold = 0;
  }

  // 4. Речь
  if (_state == ST_SPEAK) {
    _speak_t = (uint16_t)min<uint32_t>(10000, _speak_t + ms);
    int32_t s1 = emoIsinT8((uint8_t)((_tms * 21) >> 7));
    int32_t s2 = emoIsinT8((uint8_t)((_tms * 37) >> 7));
    int32_t env = (abs(s1) * 140 + abs(s2) * 116) >> 14;
    _speak_q8 = (uint16_t)constrain(env, 40, 256);
  } else {
    _speak_q8 = (_speak_q8 > 14) ? (uint16_t)(_speak_q8 - 14) : 0;
  }

  // 5. Разовые анимации
  if (_anim >= 0) {
    _anim_t = (uint16_t)min<uint32_t>(60000, _anim_t + ms);
    if (_anim_t >= ANIM_DUR[_anim]) {
      _anim = -1;
      _anim_t = 0;
    }
  } else if (_state == ST_IDLE) {
    _next_auto_ms -= (int32_t)ms;
    if (_next_auto_ms <= 0) {
      _next_auto_ms = _rndR(11000, 23000);
      if (_cfg_blink > 0) _startBlink(false);
    }
  }
}

void EmotionPlayer::update(float dt) {
  if (dt < 0.001f) dt = 0.001f;
  if (dt > 0.1f)   dt = 0.1f;
  uint32_t ms = (uint32_t)(dt * 1000.0f);
  if (ms == 0) ms = 1;

  _tms += ms;
  _emo_t += ms;
  if (_en_t != 0xFFFF) _en_t = (uint16_t)min<uint32_t>(60000, _en_t + ms);
  if (_cW < 256) _cW = (uint16_t)min<uint32_t>(256, _cW + max<uint32_t>(1, ms / 2));

  _entryStep();
  _idleStep(ms);

  memcpy(_draw, _pose, sizeof(_draw));

  // Живое дыхание
  int32_t brS = emoIsinT8((uint8_t)((_tms * 18) >> 8));
  _draw[P_CY] += (int16_t)((brS * 1150) >> 14);
  _draw[P_SY] += (int16_t)((brS * 4) >> 14);

  // Взгляд и 3D-перспектива
  _draw[(int)EYE_L + (int)EP_CX] += _sc_cx;
  _draw[(int)EYE_R + (int)EP_CX] += _sc_cx;
  _draw[(int)EYE_L + (int)EP_CY] += _sc_cy;
  _draw[(int)EYE_R + (int)EP_CY] += _sc_cy;

  int16_t persp = (int16_t)constrain(_sc_cx / 260, -24, 24);
  _draw[(int)EYE_L + (int)EP_SX] -= persp;
  _draw[(int)EYE_L + (int)EP_SY] -= persp / 2;
  _draw[(int)EYE_R + (int)EP_SX] += persp;
  _draw[(int)EYE_R + (int)EP_SY] += persp / 2;

  // Хореография движения из выбранного эффекта
  uint8_t ph = (uint8_t)(((_tms * max<uint8_t>(16, _mrate)) >> 10) & 255);
  int32_t s  = emoIsinT8(ph);
  int32_t c  = emoIcosT8(ph);
  int32_t amt = _mamt;

  switch (_motion) {
    case MN_SWAY:
      _draw[P_CX]  += (int16_t)((s * amt * 54) >> 14);
      _draw[P_ANG] += (int16_t)((c * amt * 28) >> 14);
      break;
    case MN_BOB:
      _draw[P_CY]  += (int16_t)((s * amt * 64) >> 14);
      _draw[P_SY]  += (int16_t)((c * amt) >> 14);
      _draw[P_SX]  -= (int16_t)((c * amt) >> 15);
      break;
    case MN_TREMBLE:
      if (_cfg_flags & FX_FLAG_COLD_SHIVER) {
        _draw[P_CX] += (int16_t)_rndR(-amt * 24, amt * 24);
        _draw[P_CY] += (int16_t)_rndR(-amt * 8,  amt * 8);
      } else {
        _draw[P_CX] += (int16_t)_rndR(-amt * 18, amt * 18);
        _draw[P_CY] += (int16_t)_rndR(-amt * 14, amt * 14);
      }
      break;
    case MN_FLOAT:
      _draw[P_CY] += (int16_t)((s * amt * 68) >> 14);
      _draw[P_CX] += (int16_t)((c * amt * 38) >> 14);
      break;
    case MN_PULSE:
      _draw[P_SX] += (int16_t)((s * amt) >> 13);
      _draw[P_SY] += (int16_t)((s * amt) >> 13);
      break;
    case MN_CHEW: {
      int32_t ch = abs(s);
      _draw[P_CY] += (int16_t)((ch * amt * 34) >> 14);
      _draw[P_SY] -= (int16_t)((ch * amt) >> 14);
      _draw[P_SX] += (int16_t)((ch * amt) >> 14);
      break;
    }
    case MN_SING:
      _draw[P_CX]  += (int16_t)((c * amt * 42) >> 14);
      _draw[P_CY]  += (int16_t)((abs(s) * amt * 36) >> 14);
      _draw[P_ANG] += (int16_t)((s * amt * 32) >> 14);
      break;
    case MN_SNEEZE: {
      uint32_t cyc = _emo_t % 2600;
      if (cyc < 1400) {
        _draw[P_CY] -= (int16_t)(cyc * 3);
        _draw[P_SX] -= (int16_t)(cyc / 28);
        _draw[P_SY] += (int16_t)(cyc / 38);
      } else if (cyc < 1850) {
        _draw[P_CY] += 3600;
        _draw[P_SX] += 54;
        _draw[P_SY] -= 44;
      }
      break;
    }
    case MN_DRINK:
      _draw[P_ANG] -= (int16_t)((abs(s) * amt * 34) >> 14);
      _draw[P_CY]  -= (int16_t)((abs(s) * amt * 28) >> 14);
      break;
    case MN_DANCE: {
      _draw[P_CX]  += (int16_t)((s * amt * 64) >> 14);
      _draw[P_CY]  += (int16_t)((abs(c) * amt * 48) >> 14);
      _draw[P_ANG] += (int16_t)((s * amt * 32) >> 14);
      int32_t groov = (emoIsinT8((uint8_t)(ph + 64)) * amt * 20) >> 14;
      _draw[(int)EYE_L + (int)EP_CY] += (int16_t)groov;
      _draw[(int)EYE_R + (int)EP_CY] -= (int16_t)groov;
      break;
    }
    case MN_WINK:
      if (((_emo_t / 2200) & 1) == 0 && (_emo_t % 2200) < 420) {
        _draw[(int)EYE_R + (int)EP_LU_Y]    = 236;
        _draw[(int)EYE_R + (int)EP_LL_Y]    = 220;
        _draw[(int)EYE_R + (int)EP_LL_BEND] = 165;
      }
      break;
    case MN_LAUGH: {
      int32_t lf = emoIsinT8((uint8_t)((_tms * 28) >> 7));
      _draw[P_CY] += (int16_t)((lf * amt * 46) >> 14);
      _draw[P_SY] -= (int16_t)((abs(lf) * amt) >> 14);
      _draw[P_SX] += (int16_t)((abs(lf) * amt) >> 15);
      break;
    }
    case MN_PANT: {
      int32_t pt = emoIsinT8((uint8_t)((_tms * 24) >> 7));
      _draw[P_CY] += (int16_t)((pt * amt * 34) >> 14);
      _draw[P_SY] += (int16_t)((pt * amt) >> 14);
      break;
    }
    case MN_SHAKE:
      _draw[P_CX] += (int16_t)((emoIsinT8((uint8_t)((_tms * 32) >> 7)) * amt * 52) >> 14);
      break;
    case MN_HOP: {
      int32_t hop = abs(emoIsinT8((uint8_t)((_tms * 18) >> 7)));
      _draw[P_CY] -= (int16_t)((hop * amt * 64) >> 14);
      _draw[P_SY] += (int16_t)((hop * amt) >> 13);
      _draw[P_SX] -= (int16_t)((hop * amt) >> 14);
      break;
    }
    case MN_ORBIT: {
      _draw[P_CX]  += (int16_t)((c * amt * 88) >> 14);
      _draw[P_CY]  += (int16_t)((s * amt * 72) >> 14);
      _draw[P_ANG] += (int16_t)((c * amt * 22) >> 14);
      int16_t pOrb = (int16_t)((c * amt) >> 13);
      _draw[(int)EYE_L + (int)EP_SX] -= pOrb;
      _draw[(int)EYE_R + (int)EP_SX] += pOrb;
      _draw[(int)EYE_L + (int)EP_SY] -= pOrb / 2;
      _draw[(int)EYE_R + (int)EP_SY] += pOrb / 2;
      break;
    }
    case MN_FIGURE8: {
      int32_t s2 = emoIsinT8((uint8_t)(ph * 2));
      _draw[P_CX]  += (int16_t)((s * amt * 92) >> 14);
      _draw[P_CY]  += (int16_t)((s2 * amt * 52) >> 14);
      _draw[P_ANG] += (int16_t)((c * amt * 18) >> 14);
      break;
    }
    case MN_NOD:
      _draw[P_CY] += (int16_t)((s * amt * 78) >> 14);
      _draw[P_SY] += (int16_t)((c * amt) >> 14);
      break;
    default:
      break;
  }

  // Моргание
  uint16_t b = currentBlinkQ8();
  if (b > 0) {
    int16_t lu = (int16_t)min<uint32_t>(256, b);
    int16_t ll = (int16_t)min<uint32_t>(256, (b * 3) >> 2);
    if (lu > _draw[(int)EYE_L + (int)EP_LU_Y]) _draw[(int)EYE_L + (int)EP_LU_Y] = lu;
    if (lu > _draw[(int)EYE_R + (int)EP_LU_Y]) _draw[(int)EYE_R + (int)EP_LU_Y] = lu;
    if (ll > _draw[(int)EYE_L + (int)EP_LL_Y]) _draw[(int)EYE_L + (int)EP_LL_Y] = ll;
    if (ll > _draw[(int)EYE_R + (int)EP_LL_Y]) _draw[(int)EYE_R + (int)EP_LL_Y] = ll;
    int16_t squashX = (int16_t)((b * 12) >> 8);
    _draw[(int)EYE_L + (int)EP_SX] += squashX;
    _draw[(int)EYE_R + (int)EP_SX] += squashX;
  }

  // Состояния THINK / LISTEN
  if (_state == ST_THINK) {
    int32_t sw = emoIsinT8((uint8_t)((_tms * 14) >> 8));
    _draw[(int)EYE_L + (int)EP_CX] += (int16_t)((sw * 4600) >> 14);
    _draw[(int)EYE_R + (int)EP_CX] += (int16_t)((sw * 4600) >> 14);
    _draw[(int)EYE_L + (int)EP_CY] -= 2600;
    _draw[(int)EYE_R + (int)EP_CY] -= 2600;
  } else if (_state == ST_LISTEN) {
    _draw[P_SX] += 18;
    _draw[P_SY] += 18;
  }

  // Разовые анимации
  if (_anim == 0) {
    uint8_t p = (uint8_t)((_anim_t * 256) / ANIM_DUR[0]);
    int32_t lx = (emoIcosT8(p) * 6800) >> 14;
    int32_t ly = (emoIsinT8(p) * 5200) >> 14;
    _draw[(int)EYE_L + (int)EP_CX] += (int16_t)lx;
    _draw[(int)EYE_R + (int)EP_CX] += (int16_t)lx;
    _draw[(int)EYE_L + (int)EP_CY] += (int16_t)ly;
    _draw[(int)EYE_R + (int)EP_CY] += (int16_t)ly;
  } else if (_anim == 2) {
    uint8_t p = (uint8_t)((_anim_t * 256) / ANIM_DUR[2]);
    int32_t ly = (emoIsinT8(p) * 5400) >> 14;
    _draw[(int)EYE_L + (int)EP_CY] += (int16_t)ly;
    _draw[(int)EYE_R + (int)EP_CY] += (int16_t)ly;
  } else if (_anim == 3) {
    uint8_t p = (uint8_t)((_anim_t * 256) / ANIM_DUR[3]);
    int32_t lx = (emoIsinT8(p) * 6800) >> 14;
    _draw[(int)EYE_L + (int)EP_CX] += (int16_t)lx;
    _draw[(int)EYE_R + (int)EP_CX] += (int16_t)lx;
  } else if (_anim == 4) {
    uint8_t p = (uint8_t)((_anim_t * 512) / ANIM_DUR[4]);
    int32_t dp = (emoIsinT8(p) * 48) >> 14;
    _draw[P_SX] += (int16_t)dp;
    _draw[P_SY] += (int16_t)dp;
  }
}

void EmotionPlayer::renderCustomEye(TFT_eSprite &s, int32_t ex, int32_t ey,
                                    int32_t sxQ8, int32_t syQ8,
                                    int16_t luY, int16_t luAngQ8, int16_t luBend,
                                    int16_t llY, int16_t llAngQ8, int16_t llBend,
                                    uint16_t col, bool isRight) const {
  int16_t eye[19] = {
    0, 0, (int16_t)sxQ8, (int16_t)syQ8, 0,
    128, 128, 128, 128, 128, 128, 128, 128,
    luY, luAngQ8, luBend,
    llY, llAngQ8, llBend
  };
  EyeRenderParams ep;
  ep.eyePose     = eye;
  ep.headAngQ8   = 0;
  ep.ex          = ex;
  ep.ey          = ey;
  ep.sxQ8        = sxQ8;
  ep.syQ8        = syQ8;
  ep.gazeX       = _sc_cx;
  ep.gazeY       = _sc_cy;
  ep.color       = _mono_mode ? (col ? 0xFFFF : 0x0000) : col;
  ep.extraFlags  = isRight ? _flagsR : _flagsL;
  ep.isRight     = isRight;
  ep.monoMode    = _mono_mode;
  ep.sneezeBurst = false;
  ep.tms         = _tms;
  ep.glitchSlice = _glitch_slice;
  ep.glitchDx    = _glitch_dx;
  emoRenderEye(s, ep);
}

void EmotionPlayer::renderBaseLayers(TFT_eSprite &s) const {
  uint16_t cL, cR, cFx;
  currentColors(cL, cR, cFx);

  int32_t ccx = faceCenterX();
  int32_t ccy = faceCenterY();

  int32_t psx = _draw[P_SX];
  int32_t psy = _draw[P_SY];

  int32_t lx = ccx - BASE_EYE_DX + (_draw[(int)EYE_L + (int)EP_CX] >> 8);
  int32_t ly = ccy + (_draw[(int)EYE_L + (int)EP_CY] >> 8);
  int32_t rx = ccx + BASE_EYE_DX + (_draw[(int)EYE_R + (int)EP_CX] >> 8);
  int32_t ry = ccy + (_draw[(int)EYE_R + (int)EP_CY] >> 8);

  int32_t lsx = (psx * _draw[(int)EYE_L + (int)EP_SX]) >> 8;
  int32_t lsy = (psy * _draw[(int)EYE_L + (int)EP_SY]) >> 8;
  int32_t rsx = (psx * _draw[(int)EYE_R + (int)EP_SX]) >> 8;
  int32_t rsy = (psy * _draw[(int)EYE_R + (int)EP_SY]) >> 8;

  // Защита от перекрытия и выхода за экран (по X и по Y)
  int32_t lhw = max<int32_t>(8, (BASE_EYE_HALF_W * lsx) >> 8);
  int32_t rhw = max<int32_t>(8, (BASE_EYE_HALF_W * rsx) >> 8);
  int32_t lhh = max<int32_t>(8, (BASE_EYE_HALF_H * lsy) >> 8);
  int32_t rhh = max<int32_t>(8, (BASE_EYE_HALF_H * rsy) >> 8);
  if (lx - lhw < EYE_EDGE_MARGIN) lx = EYE_EDGE_MARGIN + lhw;
  if (rx + rhw > SCREEN_W - EYE_EDGE_MARGIN) rx = SCREEN_W - EYE_EDGE_MARGIN - rhw;
  if (rx - rhw - (lx + lhw) < EYE_MIN_GAP) {
    int32_t mid = (lx + rx) / 2;
    lx = mid - EYE_MIN_GAP / 2 - lhw;
    rx = mid + EYE_MIN_GAP / 2 + rhw;
  }
  if (ly - lhh < EYE_EDGE_MARGIN) ly = EYE_EDGE_MARGIN + lhh;
  if (ly + lhh > SCREEN_H - EYE_EDGE_MARGIN) ly = SCREEN_H - EYE_EDGE_MARGIN - lhh;
  if (ry - rhh < EYE_EDGE_MARGIN) ry = EYE_EDGE_MARGIN + rhh;
  if (ry + rhh > SCREEN_H - EYE_EDGE_MARGIN) ry = SCREEN_H - EYE_EDGE_MARGIN - rhh;

  bool sneezeBurst = (_motion == MN_SNEEZE && (_emo_t % 2600) >= 1400 && (_emo_t % 2600) < 1850);

  EyeRenderParams epL;
  epL.eyePose     = &_draw[EYE_L];
  epL.headAngQ8   = _draw[P_ANG];
  epL.ex          = lx;
  epL.ey          = ly;
  epL.sxQ8        = lsx;
  epL.syQ8        = lsy;
  epL.gazeX       = _sc_cx;
  epL.gazeY       = _sc_cy;
  epL.color       = cL;
  epL.extraFlags  = _flagsL;
  epL.isRight     = false;
  epL.monoMode    = _mono_mode;
  epL.sneezeBurst = sneezeBurst;
  epL.tms         = _tms;
  epL.glitchSlice = _glitch_slice;
  epL.glitchDx    = _glitch_dx;

  EyeRenderParams epR = epL;
  epR.eyePose    = &_draw[EYE_R];
  epR.ex         = rx;
  epR.ey         = ry;
  epR.sxQ8       = rsx;
  epR.syQ8       = rsy;
  epR.color      = cR;
  epR.extraFlags = _flagsR;
  epR.isRight    = true;

  // 1) Трек левого глаза, 2) Трек правого глаза, 3) Трек эффекта
  emoRenderEye(s, epL);
  emoRenderEye(s, epR);
  emoRenderGlyph(s, _cfg_glyph, _cfg_gn, _tms, _emo_t, cFx, _mono_mode);
}

void EmotionPlayer::renderPostOverlays(TFT_eSprite &s) const {
  uint16_t cL, cR, cFx;
  currentColors(cL, cR, cFx);
  emoRenderVoiceBar(s, faceCenterX(), faceCenterY(), _speak_q8, _tms, cFx, _mono_mode);
  emoRenderStateOverlay(s, _state, _tms, cFx);
}

void EmotionPlayer::render(TFT_eSprite &s) {
  s.fillSprite(0x0000);
  renderBaseLayers(s);
  renderPostOverlays(s);
}
