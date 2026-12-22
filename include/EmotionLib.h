// ==========================================================================
// EmotionLib.h — Единая точка входа библиотеки эмоций RobotFace.
//
// Подключите #include <EmotionLib.h> в любой проект ESP32 + TFT_eSPI.
//
// Структура данных библиотеки:
//   - left_eye_anims.h  — пронумерованные анимации ЛЕВОГО глаза  (ID: 0..N)
//   - right_eye_anims.h — пронумерованные анимации ПРАВОГО глаза (ID: 0..M)
//   - effect_anims.h    — пронумерованные анимации ЭФФЕКТОВ      (ID: 0..K)
//   - emotions_map.h    — словарь эмоций: ключ -> { leftId, rightId, effectId }
// ==========================================================================
#pragma once

#include "emotion_types.h"
#include "emotion_math.h"
#include "emotion_registry.h"
#include "eye_renderer.h"
#include "effect_renderer.h"
#include "emotion_player.h"
