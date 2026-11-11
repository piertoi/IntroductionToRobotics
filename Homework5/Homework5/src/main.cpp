#include <Arduino.h>

// --- Prototipuri Funcții ---
void updateDisplay();
void handleInputAndGameLogic(unsigned long currentMillis);
void stopGame();

// --- Definire Pini ---
// Pini 74HC595[cite: 2, 6]
const int dataPin = 23;  // DS
const int clockPin = 18; // SHCP
const int latchPin = 22; // STCP

// Pini selecție digiți[cite: 2, 6]
const int digitPins[] = {25, 26, 27, 33};

// Pini Joystick[cite: 2]
const int joyY = 35;  // VRy
const int joySW = 32; // Buton (SW)

// --- Harta Segmentelor ---
// Q0=A, Q1=B, Q2=C, Q3=D, Q4=E, Q5=F, Q6=G, Q7=DP[cite: 6]
const uint8_t digitPatterns[10] = {
0b11111100, // 0
0b01100000, // 1
0b11011010, // 2
0b11110010, // 3
0b01100110, // 4
0b10110110, // 5
0b10111110, // 6
0b11100000, // 7
0b11111110, // 8
0b11110110, // 9
};

const uint8_t blankPattern = 0b00000000; // Pentru blanking (fără zerouri în față)[cite: 4]

// --- Variabile Joc ---
enum GameState { SHOW_TARGET, COUNTDOWN, STOPPED };
GameState currentState = SHOW_TARGET;

const int targetValue = 5000; //[cite: 3]
const int startValue = 9999;  //[cite: 3]
int currentValue = targetValue; 

// --- Variabile Timp (Non-blocking) ---[cite: 4]
unsigned long previousMillisCountdown = 0;
const long countdownInterval = 1; // 1 milisecundă[cite: 3]

unsigned long previousMillisDisplay = 0;
const long displayInterval = 2; // Rata de multiplexare
int currentDigitIndex = 0;

// Variabile Debouncing Buton & Cooldown Stări (Înlocuitor pentru delay)[cite: 4]
unsigned long lastDebounceTime = 0;
const long debounceDelay = 50;
bool lastButtonState = HIGH;
bool buttonState = HIGH;

unsigned long lastStateChangeTime = 0;
const long stateChangeCooldown = 250; // Așteaptă 250ms înainte de a permite o nouă acțiune din joystick

void setup() {
  Serial.begin(115200);

  pinMode(dataPin, OUTPUT);
  pinMode(clockPin, OUTPUT);
  pinMode(latchPin, OUTPUT);

  for (int i = 0; i < 4; i++) {
    pinMode(digitPins[i], OUTPUT);
    digitalWrite(digitPins[i], HIGH); 
  }

  pinMode(joySW, INPUT_PULLUP);
  
  currentValue = targetValue;
  currentState = SHOW_TARGET;
  Serial.println("Joc initializat. Misca joystick-ul in SUS pentru a incepe.");
}

void loop() {
  unsigned long currentMillis = millis(); // O singură citire millis() per loop[cite: 4]

  // 1. AFIȘAJ
  if (currentMillis - previousMillisDisplay >= displayInterval) {
    previousMillisDisplay = currentMillis;
    updateDisplay();
  }

  // 2. LOGICĂ ȘI INPUT
  handleInputAndGameLogic(currentMillis);
}

void updateDisplay() {
  digitalWrite(digitPins[currentDigitIndex], HIGH); 

  currentDigitIndex = (currentDigitIndex + 1) % 4; 

  int digits[4];
  digits[0] = (currentValue / 1000) % 10; 
  digits[1] = (currentValue / 100) % 10;  
  digits[2] = (currentValue / 10) % 10;   
  digits[3] = currentValue % 10;          

  uint8_t patternToDisplay;

  // Eliminarea zerourilor din față[cite: 4]
  bool isBlank = false;
  if (currentValue == 0 && currentDigitIndex < 3) {
    isBlank = true;
  } else if (currentDigitIndex == 0 && currentValue < 1000) {
    isBlank = true;
  } else if (currentDigitIndex == 1 && currentValue < 100) {
    isBlank = true;
  } else if (currentDigitIndex == 2 && currentValue < 10) {
    isBlank = true;
  }

  if (isBlank) {
    patternToDisplay = blankPattern;
  } else {
    patternToDisplay = digitPatterns[digits[currentDigitIndex]];
  }

  // MSBFIRST conform schemei[cite: 6]
  digitalWrite(latchPin, LOW);
  shiftOut(dataPin, clockPin, MSBFIRST, patternToDisplay); 
  digitalWrite(latchPin, HIGH);

  digitalWrite(digitPins[currentDigitIndex], LOW);
}

void handleInputAndGameLogic(unsigned long currentMillis) {
  int yVal = analogRead(joyY);
  
  // Debouncing non-blocking[cite: 4]
  bool reading = digitalRead(joySW);
  if (reading != lastButtonState) {
    lastDebounceTime = currentMillis;
  }
  if ((currentMillis - lastDebounceTime) > debounceDelay) {
    if (reading != buttonState) {
      buttonState = reading;
    }
  }
  lastButtonState = reading;

  switch (currentState) {
    
    case SHOW_TARGET:
      // Verificăm axa Y ȘI dacă a trecut timpul de cooldown (înlocuiește delay)
      if (yVal < 1000 && (currentMillis - lastStateChangeTime > stateChangeCooldown)) { 
        currentState = COUNTDOWN;
        currentValue = startValue; 
        lastStateChangeTime = currentMillis; // Salvăm momentul schimbării stării
        Serial.println("Countdown pornit!");
      }
      break;

    case COUNTDOWN:
      if (currentMillis - previousMillisCountdown >= countdownInterval) {
        previousMillisCountdown = currentMillis;
        if (currentValue > 0) {
          currentValue--;
        } else {
          stopGame(); //[cite: 3]
        }
      }

      if (buttonState == LOW && (currentMillis - lastStateChangeTime > stateChangeCooldown)) {
        stopGame();
        lastStateChangeTime = currentMillis;
      }
      break;

    case STOPPED:
      if (yVal > 3000 && (currentMillis - lastStateChangeTime > stateChangeCooldown)) {
        currentState = SHOW_TARGET;
        currentValue = targetValue;
        lastStateChangeTime = currentMillis;
        Serial.println("Joc resetat!");
      }
      break;
  }
}

void stopGame() {
  currentState = STOPPED;
  
  int error = abs(currentValue - targetValue); //[cite: 4]
  
  Serial.println("--- JOC OPRIT ---");
  Serial.print("Target: ");
  Serial.println(targetValue);
  Serial.print("Valoare oprita: ");
  Serial.println(currentValue);
  Serial.print("Eroare (Error): ");
  Serial.println(error);
  Serial.println("Misca joystick-ul in JOS pentru a reseta.");
}