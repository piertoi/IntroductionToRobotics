#include <Arduino.h>

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

const int buttonPin = 21;
const int ledPin = 18;
const unsigned long debounceDelay = 30;
const int BlinkingInterval = 1000;
const unsigned long longPressDuration = 1000;

// --- Variabile pentru Întrerupere ---
volatile bool interruptFlag = false;

void IRAM_ATTR handleButtonInterrupt() {
  interruptFlag = true;
}

// --- Variabile de Timp și Stare ---
unsigned long lastDebounceTime = 0;
unsigned long LastBlink = 0;
unsigned long lastLampBlinkTime = 0;

bool builtInLedState = LOW;
bool lampBlinkState = false;

unsigned long pressStartTime = 0;
bool longPressHandled = false;

enum class ModLampa {
  OFF = 0,
  DIM = 1,
  FULL = 2,
  BLINK = 3
};

ModLampa modCurent = ModLampa::OFF;

// Automat de stări 
enum class StareButon {
  IDLE,
  VALIDARE_APASARE,
  APASAT,
  VALIDARE_ELIBERARE
};

StareButon stareButon = StareButon::IDLE;

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  analogWrite(ledPin, 0); 
  Serial.begin(115200);

  attachInterrupt(digitalPinToInterrupt(buttonPin), handleButtonInterrupt, FALLING);
}

void loop() {
  unsigned long currentTime = millis();

  // --- LOGICA DE VALIDARE A BUTONULUI folosind if / else if ---
  if (stareButon == StareButon::IDLE) {
    
    // Așteptăm ca ISR-ul să semnaleze un posibil eveniment
    if (interruptFlag) {
      interruptFlag = false; 
      lastDebounceTime = currentTime;
      stareButon = StareButon::VALIDARE_APASARE;
    }
    
  } else if (stareButon == StareButon::VALIDARE_APASARE) {
    
    // Așteptăm să treacă timpul de debounce pentru a confirma apăsarea
    if (currentTime - lastDebounceTime >= debounceDelay) {
      if (digitalRead(buttonPin) == LOW) {
        stareButon = StareButon::APASAT;
        pressStartTime = currentTime;
        longPressHandled = false;
      } else {
        stareButon = StareButon::IDLE; 
      }
    }
    
  } else if (stareButon == StareButon::APASAT) {
    
    // Monitorizăm timpul pentru a detecta o apăsare lungă (Long Press)
    if (!longPressHandled && (currentTime - pressStartTime >= longPressDuration)) {
      modCurent = ModLampa::OFF;
      analogWrite(ledPin, 0);
      longPressHandled = true;
      Serial.println("Long press detectat: Lampa OFF!");
    }

    // Verificăm dacă butonul a fost eliberat fizic
    if (digitalRead(buttonPin) == HIGH) {
      lastDebounceTime = currentTime;
      stareButon = StareButon::VALIDARE_ELIBERARE;
    }
    
  } else if (stareButon == StareButon::VALIDARE_ELIBERARE) {
    
    // Așteptăm să treacă timpul de debounce pentru a confirma eliberarea
    if (currentTime - lastDebounceTime >= debounceDelay) {
      if (digitalRead(buttonPin) == HIGH) {
        
        stareButon = StareButon::IDLE;
        
        // Executăm acțiunea de Short Press
        if (!longPressHandled) {
          if (modCurent == ModLampa::OFF) {
            modCurent = ModLampa::DIM;
            analogWrite(ledPin, 63);
          } else if (modCurent == ModLampa::DIM) {
            modCurent = ModLampa::FULL;
            analogWrite(ledPin, 255);
          } else if (modCurent == ModLampa::FULL) {
            modCurent = ModLampa::BLINK;
            lastLampBlinkTime = currentTime;
            lampBlinkState = true;
            analogWrite(ledPin, 255);
          } else if (modCurent == ModLampa::BLINK) {
            modCurent = ModLampa::OFF;
            analogWrite(ledPin, 0);
          }
          Serial.print("Short press: Mod curent este ");
          Serial.println((int)modCurent);
        }
      } else {
        stareButon = StareButon::APASAT;
      }
    }
  }

  // --- COMPORTAMENT CONTINUU PENTRU MODUL BLINK (Lampa externă) ---
  if (modCurent == ModLampa::BLINK) {
    if (currentTime - lastLampBlinkTime >= BlinkingInterval) {
      lastLampBlinkTime = currentTime;
      lampBlinkState = !lampBlinkState;
      if (lampBlinkState) {
        analogWrite(ledPin, 255);
      } else {
        analogWrite(ledPin, 0);
      }
    }
  }

  // --- HEARTBEAT PENTRU LED_BUILTIN ---
  if (currentTime - LastBlink >= BlinkingInterval) {
    LastBlink = currentTime;
    builtInLedState = !builtInLedState;
    digitalWrite(LED_BUILTIN, builtInLedState);
  }
}