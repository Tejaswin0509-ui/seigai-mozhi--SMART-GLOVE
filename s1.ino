#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Set to 0x3F (or 0x27 if your scanner reported 0x27)
LiquidCrystal_I2C lcd(0x3F, 16, 2);

// Change FIFTH_PIN to A7 if your 5th flex sensor is on A7
const int FIFTH_PIN = A6;
const int sensorPins[5] = {A0, A1, A2, A3, FIFTH_PIN};
const int spkPin = 8;

// Midpoints from latest readings: A0(79-92), A1(70-80), A2(99-103), A3(114-130), A6(102-126)
int bendThresholds[5] = {86, 75, 101, 122, 114};
const int margin = 2;

enum GloveMode {
  MODE_PHRASES,
  MODE_MORSE
};

GloveMode currentMode = MODE_PHRASES;
String lastLCDLine2 = "";

// Morse & SOS state
String currentCode = "";
String decodedText = "";
bool sosActive = false;

struct MorseMap {
  const char* code;
  char letter;
};

const MorseMap morseTable[] = {
  {".-", 'A'}, {"-...", 'B'}, {"-.-.", 'C'}, {"-..", 'D'}, {".", 'E'},
  {"..-.", 'F'}, {"--.", 'G'}, {"....", 'H'}, {"..", 'I'}, {".---", 'J'},
  {"-.-", 'K'}, {".-..", 'L'}, {"--", 'M'}, {"-.", 'N'}, {"---", 'O'},
  {".--.", 'P'}, {"--.-", 'Q'}, {".-.", 'R'}, {"...", 'S'}, {"-", 'T'},
  {"..-", 'U'}, {"...-", 'V'}, {".--", 'W'}, {"-..-", 'X'}, {"-.--", 'Y'},
  {"--..", 'Z'}, {"-----", '0'}, {".----", '1'}, {"..---", '2'},
  {"...--", '3'}, {"....-", '4'}, {".....", '5'}, {"-....", '6'},
  {"--...", '7'}, {"---..", '8'}, {"----.", '9'}
};
const int tableSize = sizeof(morseTable) / sizeof(morseTable[0]);

// Values rise above bendThresholds when bent
bool isBent(int index, bool currentlyBent) {
  int val = analogRead(sensorPins[index]);
  if (currentlyBent) {
    return val > (bendThresholds[index] - margin);
  }
  return val > (bendThresholds[index] + margin);
}

void showPhraseLine2(const String& msg) {
  if (msg == lastLCDLine2) return;
  lastLCDLine2 = msg;
  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);
  lcd.print(msg);
}

char decodeMorse(const String& code) {
  for (int i = 0; i < tableSize; i++) {
    if (code == morseTable[i].code) return morseTable[i].letter;
  }
  return '?';
}

void updateMorseLCD() {
  lcd.clear();
  if (sosActive) {
    lcd.setCursor(0, 0);
    lcd.print("!! SOS ACTIVE !!");
    lcd.setCursor(0, 1);
    lcd.print("S4/S5:CLR S5L:PH");
    return;
  }
  lcd.setCursor(0, 0);
  lcd.print("M:");
  lcd.print(currentCode.length() > 13 ? currentCode.substring(currentCode.length() - 13) : currentCode);

  lcd.setCursor(0, 1);
  lcd.print("T:");
  lcd.print(decodedText.length() > 13 ? decodedText.substring(decodedText.length() - 13) : decodedText);
}

void playMorseSOS() {
  static unsigned long stepStart = 0;
  static int step = 0;
  static bool initialized = false;

  struct ToneStep {
    int freq;
    unsigned long dur;
  };

  const int f = 2000;
  const int dotMs = 140;
  const int dashMs = 420;
  const int gapMs = 140;
  const int letterGapMs = 420;

  static const ToneStep pattern[] = {
    {f, dotMs}, {0, gapMs}, {f, dotMs}, {0, gapMs}, {f, dotMs},
    {0, letterGapMs},
    {f, dashMs}, {0, gapMs}, {f, dashMs}, {0, gapMs}, {f, dashMs},
    {0, letterGapMs},
    {f, dotMs}, {0, gapMs}, {f, dotMs}, {0, gapMs}, {f, dotMs},
    {0, 1200}
  };
  const int numSteps = sizeof(pattern) / sizeof(pattern[0]);
  unsigned long now = millis();

  if (!initialized) {
    initialized = true;
    step = 0;
    stepStart = now;
    if (pattern[0].freq > 0) tone(spkPin, pattern[0].freq);
    else noTone(spkPin);
  }

  if (now - stepStart >= pattern[step].dur) {
    stepStart = now;
    step = (step + 1) % numSteps;
    if (pattern[step].freq > 0) tone(spkPin, pattern[step].freq);
    else noTone(spkPin);
  }
}

void cancelSOSInMorseMode() {
  sosActive = false;
  currentCode = "";
  decodedText = "";
  noTone(spkPin);
  Serial.println("SOS_CANCELLED");
  tone(spkPin, 600, 100);
  updateMorseLCD();
}

void switchToMorseMode() {
  currentMode = MODE_MORSE;
  currentCode = "";
  decodedText = "";
  sosActive = false;
  lastLCDLine2 = "";
  noTone(spkPin);

  Serial.println("MODE:MORSE");
  tone(spkPin, 1000, 120);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("MORSE / SOS MODE");
  lcd.setCursor(0, 1);
  lcd.print("S1:. S2:- S3:OK ");
  delay(1200);
  updateMorseLCD();
}

void switchToPhraseMode() {
  currentMode = MODE_PHRASES;
  currentCode = "";
  decodedText = "";
  sosActive = false;
  lastLCDLine2 = "";
  noTone(spkPin);

  Serial.println("MODE:PHRASES");
  tone(spkPin, 650, 150);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Saigai Mozhi");
  showPhraseLine2("onnum Illa");
  delay(500);
}

void runPhraseMode() {
  // S5: Hold > 1.2s for Morse Mode, short bend for "Help Venum"
  if (isBent(4, false)) {
    unsigned long holdStart = millis();
    while (isBent(4, true)) {
      if (millis() - holdStart > 1200) {
        switchToMorseMode();
        return;
      }
      delay(10);
    }
    Serial.println("Help Venum");
    showPhraseLine2("Help Venum");
    tone(spkPin, 1200, 200);
    delay(1500);
    return;
  }

  if (isBent(0, false)) {
    Serial.println("bathroom poganu");
    showPhraseLine2("bathroom");
    tone(spkPin, 700, 120);
    delay(1500);
  } else if (isBent(1, false)) {
    Serial.println("Thanni Venum");
    showPhraseLine2("Thanni Venum");
    tone(spkPin, 800, 120);
    delay(1500);
  } else if (isBent(2, false)) {
    Serial.println("saapaadu Venum");
    showPhraseLine2("saapaadu Venum");
    tone(spkPin, 900, 120);
    delay(1500);
  } else if (isBent(3, false)) {
    Serial.println("fruits Venum");
    showPhraseLine2("fruits Venum");
    tone(spkPin, 1000, 120);
    delay(1500);
  } else {
    showPhraseLine2("onnum Illa");
    delay(80);
  }
}

void runMorseMode() {
  // S5: Hold > 1.2s to return to Phrase Mode; short bend cancels SOS or clears currentCode
  if (isBent(4, false)) {
    unsigned long holdStart = millis();
    while (isBent(4, true)) {
      if (millis() - holdStart > 1200) {
        switchToPhraseMode();
        return;
      }
      delay(10);
    }
    if (sosActive) {
      cancelSOSInMorseMode();
    } else {
      currentCode = "";
      Serial.println("MORSE:CLEAR");
      tone(spkPin, 500, 90);
      updateMorseLCD();
    }
    while (isBent(4, true)) delay(10);
    delay(150);
    return;
  }

  if (sosActive) {
    // S4 (A3) short bend also cancels SOS while staying in Morse Mode
    if (isBent(3, false)) {
      cancelSOSInMorseMode();
      while (isBent(3, true)) delay(10);
      delay(150);
      return;
    }
    playMorseSOS();
    return;
  }

  // S1 (A0): DOT (.)
  if (isBent(0, false)) {
    if (currentCode.length() < 12) currentCode += '.';
    Serial.println("MORSE:.");
    tone(spkPin, 900, 110);
    updateMorseLCD();
    while (isBent(0, true)) delay(10);
    delay(140);
  }

  // S2 (A1): DASH (-)
  if (isBent(1, false)) {
    if (currentCode.length() < 12) currentCode += '-';
    Serial.println("MORSE:-");
    tone(spkPin, 600, 280);
    updateMorseLCD();
    while (isBent(1, true)) delay(10);
    delay(140);
  }

  // S3 (A2): COMMIT LETTER (spell "SOS" to trigger alarm)
  if (isBent(2, false)) {
    if (currentCode.length() > 0) {
      char ch = decodeMorse(currentCode);
      decodedText += ch;
      currentCode = "";
      Serial.print("CHAR:");
      Serial.println(ch);
      tone(spkPin, 1100, 80);

      if (decodedText.endsWith("SOS")) {
        sosActive = true;
        Serial.println("SOS_ACTIVE");
      }
      updateMorseLCD();
    }
    while (isBent(2, true)) delay(10);
    delay(150);
  }

  // S4 (A3): SPACE
  if (isBent(3, false)) {
    if (currentCode.length() == 0 && decodedText.length() > 0 && !decodedText.endsWith(" ")) {
      decodedText += ' ';
      Serial.println("CHAR:_");
      tone(spkPin, 750, 60);
      updateMorseLCD();
    }
    while (isBent(3, true)) delay(10);
    delay(140);
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(spkPin, OUTPUT);

  Wire.begin();
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Saigai Mozhi");
  showPhraseLine2("onnum Illa");
}

void loop() {
  if (currentMode == MODE_PHRASES) {
    runPhraseMode();
  } else {
    runMorseMode();
  }
}