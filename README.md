# WASAPI Loopback for Godot

Расширение (GDExtension), позволяющее захватывать системный звук Windows (loopback) и использовать его внутри аудиосистемы Godot.

## Возможности

- Захват звука, воспроизводимого на устройстве вывода по умолчанию (браузер, медиаплееры, игры, любые приложения)
- Работа через Windows WASAPI (`IAudioClient` с флагом `AUDCLNT_STREAMFLAGS_LOOPBACK`)
- Поддержка shared mode (обычно 32-bit float, 48 kHz, стерео)
- Передача захваченного звука в `AudioStreamGenerator` для использования в шинах Godot (`AudioEffectSpectrumAnalyzer` и др.)
- Не требует установки виртуальных аудиоустройств (VB-Cable и т.п.)

## Требования

- Windows 10/11
- Godot 4.5+ (собрано с `godot-cpp` ветки 4.5, совместимо с более новыми)
- Компилятор MinGW-w64 (только для пересборки; готовая DLL уже включена)

## Установка

1. Скопируйте папку `wasapi_loopback` в `<ваш проект>/addons/`
2. Убедитесь, что структура такая:

```
addons/
└── wasapi_loopback/
    ├── bin/
    │   └── gdexample.windows.template_debug.x86_64.dll
    └── gdexample.gdextension
```

3. Откройте проект в Godot — класс `WASAPILoopback` должен появиться в списке доступных классов.

## Использование

### Проверка загрузки

```gdscript
print(ClassDB.class_exists("WASAPILoopback"))  # должно быть true
```

### Захват звука

```gdscript
extends AudioStreamPlayer

var capture: WASAPILoopback
var playback: AudioStreamGeneratorPlayback

func _ready() -> void:
    var generator := AudioStreamGenerator.new()
    generator.mix_rate = 48000.0
    generator.buffer_length = 0.05
    stream = generator
    bus = "Audio"  # шина с AudioEffectSpectrumAnalyzer
    play()
    playback = get_stream_playback() as AudioStreamGeneratorPlayback

    capture = WASAPILoopback.new()
    capture.start()

func _process(_delta: float) -> void:
    if playback == null or capture == null:
        return
    var bytes := capture.get_buffer()
    if bytes.is_empty():
        return
    var data := bytes.to_float32_array()
    var frames := int(data.size() / 2.0)
    frames = min(frames, playback.get_frames_available())
    for i in frames:
        playback.push_frame(Vector2(data[i * 2], data[i * 2 + 1]))
```

### Отключение захвата

```gdscript
capture.stop()
```

## API

| Метод | Описание |
|-------|----------|
| `start()` | Запускает захват системного звука в фоновом потоке |
| `stop()` | Останавливает захват и освобождает COM-ресурсы |
| `get_buffer()` | Возвращает `PackedByteArray` с накопленными PCM-данными и очищает буфер |
| `get_sample_rate()` | Частота дискретизации (обычно 48000) |
| `get_channels()` | Количество каналов (обычно 2) |
| `get_bits_per_sample()` | Разрядность (обычно 32, float) |

## Ограничения и особенности

- Захватывается только устройство вывода по умолчанию. Если пользователь переключит устройство во время работы, захват продолжит идти со старого устройства.
- Задержка зависит от буфера WASAPI и `AudioStreamGenerator.buffer_length` (рекомендуется 0.03–0.08 с).
- В shared mode формат может отличаться от 48 кГц / стерео — проверяйте `get_sample_rate()` и `get_channels()` перед настройкой `AudioStreamGenerator`.
- Не работает на Linux/macOS (только Windows).
- Для сборки требуется MinGW-w64 или MSVC; готовая DLL включена.

## Поддерживаемые платформы

| Платформа | Поддержка | Примечание |
|-----------|-----------|------------|
| **Windows 10 / 11** | ✅ Работает | Основная платформа, протестировано |
| **Windows 7 / 8 / 8.1** | ⚠️ Вероятно работает | API поддерживается, но не тестировалось; возможны проблемы. |
| **Linux / macOS / Android / iOS / Web** | ❌ Не работает | Нет WASAPI |

## Лицензия

MIT © 2026 XDev
