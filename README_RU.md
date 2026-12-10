# AI Vocal Mixer — Windows VST3 (исходный проект)

Это исходный проект плагина для FL Studio под Windows. Внутри есть DSP-обработка и кнопка Auto Mix с анализом входящего аудиосигнала.

## Что умеет текущий прототип
- VST3 для Windows x64 (сборка через JUCE/CMake)
- Input / Output gain, Dry/Wet
- Low Cut, Presence
- Компрессия
- Упрощённый De-Esser
- Saturation
- Delay / простая ambience-обработка
- Измерители входного RMS и Peak
- Auto Mix анализирует уровень, crest factor и высокочастотную активность, затем выставляет стартовые параметры

**Честно:** это не обученная нейросеть и не финальный коммерческий микшер. Auto Mix здесь — эвристический анализ аудио, который подбирает начальные настройки. Де-эссер, delay и ambience — облегчённые прототипы, их нужно дорабатывать на реальных вокальных записях. Обязательно сравнивай Dry/Wet и слушай результат.

## Сборка (нужна один раз)
Нужны:
- Visual Studio 2022, workload **Desktop development with C++**
- CMake 3.22+
- JUCE 7 или JUCE 8

1. Установи Visual Studio 2022 с C++.
2. Скачай JUCE с https://juce.com/ и распакуй, например, в `C:\JUCE`.
3. Открой PowerShell в папке проекта.
4. Выполни:

```powershell
cmake -S . -B build -DJUCE_DIR="C:/JUCE"
cmake --build build --config Release
```

5. Ищи плагин здесь:

`build\AIVocalMixer_artefacts\Release\VST3\AI Vocal Mixer.vst3`

6. Скопируй папку `AI Vocal Mixer.vst3` в:

`C:\Program Files\Common Files\VST3`

7. В FL Studio: **Options → Manage plugins → Find installed plugins**.

## Важно
В этой среде проект не был собран под Windows и не был проверен внутри FL Studio. Поэтому я не могу честно обещать, что бинарник уже готов. Если компилятор выдаст ошибку, пришли скрин или текст ошибки — поправим конкретно её.
