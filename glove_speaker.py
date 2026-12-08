import os
import tempfile
import time
import serial
from gtts import gTTS
import pygame

PORT = "COM9"   # Change to your Arduino Nano's COM port (e.g., COM3, COM5, COM9)
BAUD = 9600

pygame.mixer.init()

# Format: serial_text -> (spoken_text, language_code)
spoken_map = {
    "bathroom poganu": ("பாத்ரூம் போகணும்", "ta"),
    "Thanni Venum": ("தண்ணி வேணும்", "ta"),
    "saapaadu Venum": ("சாப்பாடு வேணும்", "ta"),
    "fruits Venum": ("பழங்கள் வேணும்", "ta"),
    "Help Venum": ("உதவி வேணும்", "ta"),
    "SOS_ACTIVE": ("Emergency! S O S active!", "en"),
}

def speak(text, lang="en"):
    with tempfile.NamedTemporaryFile(delete=False, suffix=".mp3") as tmp:
        mp3_path = tmp.name
    try:
        gTTS(text=text, lang=lang).save(mp3_path)
        pygame.mixer.music.load(mp3_path)
        pygame.mixer.music.play()
        while pygame.mixer.music.get_busy():
            time.sleep(0.05)
        pygame.mixer.music.unload()
    finally:
        if os.path.exists(mp3_path):
            os.remove(mp3_path)

while True:
    try:
        with serial.Serial(PORT, BAUD, timeout=1) as ser:
            print(f"Listening on {PORT} at {BAUD} baud... (Ctrl+C to stop)")
            while True:
                raw = ser.readline().decode("utf-8", errors="ignore").strip()
                if not raw:
                    continue
                print("Glove:", raw)

                if raw in spoken_map:
                    phrase, lang = spoken_map[raw]
                    speak(phrase, lang)
                elif raw.startswith("CHAR:") and not raw.endswith("_"):
                    letter = raw.split(":", 1)[1].strip()
                    if letter:
                        speak(f"Letter {letter}", "en")
    except serial.SerialException as e:
        print(f"Port error on {PORT}: {e}. Retrying in 2s...")
        time.sleep(2)