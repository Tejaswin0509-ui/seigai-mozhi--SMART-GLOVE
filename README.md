# Saigai Mozhi
Wearable dual-mode sign-language and Morse/SOS gesture-to-speech smart glove using Arduino Nano, five flex sensors, buzzer, 16x2 I2C LCD, and Python.

## Files
- `s1.ino`: Arduino Nano firmware for Phrase Mode and Morse/SOS Mode.
- `glove_speaker.py`: Host Python script reading `COM9` serial output and speaking phrases via `gTTS` and `pygame`.

## Pins & Calibration
- **Flex Sensors:** `A0`, `A1`, `A2`, `A3`, `A6`
- **Bend Thresholds:** `{86, 75, 101, 122, 114}` with `margin = 2`
- **Buzzer:** Pin `8`
- **I2C LCD:** 16x2 on `A4` (SDA) and `A5` (SCL)
