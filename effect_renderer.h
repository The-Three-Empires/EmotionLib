// ==========================================================================
// effect_renderer.h — Модульный отрисовщик эффектов, оверлеев и индикаторов
// состояния библиотеки EmotionLib.
// Поддерживает все встроенные глифы (GlyphKind) и кастомные C++ колбэки
// (emoRegisterEffectCallback).
// ==========================================================================
#pragma once
#include "emotion_types.h"

void emoRenderGlyph(TFT_eSprite &s, uint8_t glyphId, uint8_t glyphCount,
                    uint32_t tms, uint32_t emoMs,
                    uint16_t color, bool monoMode);

void emoRenderVoiceBar(TFT_eSprite &s, int32_t ccx, int32_t ccy,
                       uint16_t speakQ8, uint32_t tms,
                       uint16_t color, bool monoMode);

void emoRenderStateOverlay(TFT_eSprite &s, RobotState state,
                           uint32_t tms, uint16_t color);
