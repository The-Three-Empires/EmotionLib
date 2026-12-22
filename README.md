# EmotionLib — модульная библиотека эмоций для ESP32 / TFT_eSPI

Библиотека разделяет каждую эмоцию на **3 независимые пронумерованные части** и связывает их через единую таблицу ключей.

## Установка и скачивание

### Вариант 1: Через `platformio.ini` (рекомендуется)
Добавьте репозиторий в `lib_deps` вашего проекта PlatformIO:
```ini
lib_deps =
    bodmer/TFT_eSPI@^2.5.43
    https://github.com/The-Three-Empires/EmotionLib.git
```

### Вариант 2: Через Git
```bash
cd lib
git clone https://github.com/The-Three-Empires/EmotionLib.git
```

### Вариант 3: Скачать ZIP вручную
1. Нажмите зелёную кнопку **Code → Download ZIP** на странице репозитория.
2. Распакуйте архив в папку `lib/EmotionLib/` вашего проекта (в корне библиотеки должны лежать `library.json`, `README.md`, папки `include/` и `src/`).
3. Подключите библиотеку в коде: `#include <EmotionLib.h>`.

## Структура файлов (`lib/EmotionLib/include/` и `lib/EmotionLib/src/`)

| Файл | Назначение |
|---|---|
| `include/left_eye_anims.h` | **[Файл 1/3]** Пронумерованный каталог анимаций **левого глаза** (`0..N`) |
| `include/right_eye_anims.h` | **[Файл 2/3]** Пронумерованный каталог анимаций **правого глаза** (`0..M`) |
| `include/effect_anims.h` | **[Файл 3/3]** Пронумерованный каталог **эффектов** (`0..K`: глиф, движение, взгляд, вход, цвет) |
| `include/emotions_map.h` | **Таблица эмоций**: `ключ -> { leftEyeId, rightEyeId, effectId }` + рус. имя + теги чат-бота |
| `include/emotion_registry.h`, `src/emotion_registry.cpp` | Единый реестр: поиск по ключу/ID, сборка тройки `{L, R, FX}`, динамическая регистрация в RAM |
| `include/eye_renderer.h`, `src/eye_renderer.cpp` | Отрисовщик одного глаза (Q4-сглаживание, сердце, спираль, X, арки, скан, блики) |
| `include/effect_renderer.h`, `src/effect_renderer.cpp` | Отрисовщик эффектов, глифов, голосового эквалайзера, статусов и кастомных C++ колбэков |
| `include/emotion_player.h`, `src/emotion_player.cpp` | Ядро проигрывания (`EmotionPlayer`): берёт `{L, R, FX}` по ключу и плавно анимирует |
| `include/EmotionLib.h` | Единый заголовок для подключения `#include <EmotionLib.h>` |

## Как масштабировать за 5 секунд

### 1. Собрать новую эмоцию из существующих частей
Просто добавьте **одну строку** в конец `emotions_map.h`:
```cpp
{ "happy_wink", "ВЕСЁЛЫЙ ПОДМИГ", "VESELY_WINK", "весёлый подмиг,подмигни весело", { 1, 10, 17 } },
```
Здесь `1` — левый глаз (`happy`), `10` — правый глаз (`wink`), `17` — эффект (`victorious`, круговой прокрут 360°).
После сборки эмоция **автоматически** появится в отрисовщике, веб-пульте, API `/api/emotions`, на тачскрине и в промпте ИИ чат-бота!

### 2. Добавить новую анимацию левого глаза / правого глаза / эффекта
Допишите строку со следующим номером (`49`, `50`, ...) в `left_eye_anims.h`, `right_eye_anims.h` или `effect_anims.h` и используйте этот номер в `emotions_map.h` (или в `.yaml`/`.json` файле через `anims: 49, 10, 17`).

### 3. Программное использование в любом проекте ESP32 + TFT_eSPI
```cpp
#include <EmotionLib.h>

EmotionPlayer player;
player.begin();

// Запуск по ключу из emotions_map.h:
player.playByKey("happy");

// Или прямое комбинирование любых { левый, правый, эффект }:
player.playAnims(1, 10, 17);

// В loop():
player.update(dt);
player.render(sprite);
```

### 4. Кастомный C++ эффект по номеру глифа
```cpp
emoRegisterEffectCallback(40, [](TFT_eSprite &s, uint32_t tms, uint32_t emoMs, uint16_t col, bool mono) {
  s.drawCircle(120, 44, 18 + (tms / 80) % 6, col);
});
```
