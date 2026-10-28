#include <Arduino.h>
#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

const int outsideLedPin=32;
const int Potentiometru=25;
const int Faza=18;
const int BuildInLed=LED_BUILTIN;
const int RedRgbPin=27;
const int GreenRgbPin=14;
const int BlueRgbPin=12;
unsigned long blinkingInterval=1000;
unsigned long lastBlink=0;
int ledState=HIGH;
double valoareSenzor=0;
double intensitateLed=0;
bool viz=false;
void setup() {
Serial.begin(115200);
pinMode(outsideLedPin, OUTPUT);
pinMode(Potentiometru, INPUT);
pinMode(Faza, OUTPUT);
pinMode(BuildInLed, OUTPUT);
pinMode(RedRgbPin, OUTPUT);
pinMode(GreenRgbPin, OUTPUT);
pinMode(BlueRgbPin, OUTPUT);
digitalWrite(Faza, HIGH);
}

void loop() {
  unsigned long currentTime = millis();
  if (currentTime - lastBlink >= blinkingInterval) {
    lastBlink = currentTime;
    ledState = !ledState;
    digitalWrite(BuildInLed, ledState);
  }
  valoareSenzor = analogRead(Potentiometru);
  intensitateLed = valoareSenzor / 16.1;
  analogWrite(outsideLedPin, intensitateLed);
  if(valoareSenzor<1365){
    digitalWrite(RedRgbPin, LOW);
    digitalWrite(GreenRgbPin, LOW);
    digitalWrite(BlueRgbPin, HIGH);
  }
  if(valoareSenzor>1365 and valoareSenzor<2730){
    digitalWrite(RedRgbPin, HIGH);
    digitalWrite(GreenRgbPin, HIGH);
    digitalWrite(BlueRgbPin, LOW);
    viz=true;
  }
  if(valoareSenzor>2740){
    digitalWrite(RedRgbPin, HIGH);
    digitalWrite(GreenRgbPin, LOW);
    digitalWrite(BlueRgbPin, LOW);
  }
  if(valoareSenzor>2730 and viz== true){
    tone(23, 1000, 20);
    viz=false;
  }
    if (millis()%1000==0) {
        Serial.print(valoareSenzor);
        Serial.print("\n");
        Serial.print(intensitateLed);
        Serial.print("\n");
        if(valoareSenzor<1365){
            Serial.print("Low");
            Serial.print("\n");
        }
        if(valoareSenzor>1365 and valoareSenzor<2730){
            Serial.print("Medium");
            Serial.print("\n");
        }
        if(valoareSenzor>2740){
            Serial.print("High");
            Serial.print("\n");
        }
    }
}