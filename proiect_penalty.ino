#include <Servo.h>

#define JOY_X A0
#define SERVO_PIN 8

const int UNGHI_MIN = 30;     //cat se apleaca portarul 
const int UNGHI_MAX = 150; 

Servo portar;

int ultimulUnghi = -100;

void miscaPortar() {
    int unghi = map(analogRead(JOY_X), 0, 1023, UNGHI_MIN, UNGHI_MAX);
    if (abs(unghi - ultimulUnghi) >= 2) {
       portar.write(unghi);
       ultimulUnghi = unghi;
    }
}

//ca portarul sa se miste fluent
void asteapta(unsigned long ms) {
    unsigned long start = millis();
    while (millis() - start < ms) {
      miscaPortar();
      delay(5);
    }
}

void setup() {
    Serial.begin(9600);
    portar.attach(SERVO_PIN);
    miscaPortar();
}

void loop() {
    asteapta(250);
    Serial.print(F("Joystick: "));
    Serial.print(analogRead(JOY_X));
    Serial.print(F("   Unghi portar:   "));
    Serial.println(ultimulUnghi);
}