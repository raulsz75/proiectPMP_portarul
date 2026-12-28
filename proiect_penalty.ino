#include <Servo.h>

#define JOY_X A0
#define SERVO_PIN 8
#define ECHO_PIN 6
#define TRIG_PIN 7
#define BUZZER_PIN 4

const bool BUZZER_PASIV = true;
const int PRAG_GOL_CM = 13;
const int UNGHI_MIN = 30;     //cat se apleaca portarul 
const int UNGHI_MAX = 150; 

Servo portar;

int ultimulUnghi = -100;
int prag = PRAG_GOL_CM;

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

//pt senzor
int citesteDistanta() {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    unsigned long timp = pulseIn(ECHO_PIN, HIGH, 15000UL);

    if (timp == 0) {
        return 999;
    }

    return timp / 58;
}

void calibreazaSenzor() {
    const uint8_t N = 15;
    int citiri[N];

    for (uint8_t i = 0; i < N; i++) {
        int d = citesteDistanta();
        int8_t j = i - 1;
        while (j >= 0 && citiri[j] > d) {
            citiri[j + 1] = citiri[j];
            j--;
        }
        citiri[j + 1] = d;
        asteapta(40);
    }

    int goala = citiri[N / 2];
    prag = PRAG_GOL_CM;

    if (goala - 3 < prag) {
        prag = goala - 3;
    }

    if (prag < 3) {
        prag = 3;
    }

    Serial.print(F("Poarta goala(cm): "));
    Serial.print(goala);
    Serial.print(F("   Prag gol (cm):  "));
    Serial.println(prag);
}

//SUNETE

//alterneaza rapid doua frecvente inalte
void fluier() {
    if (BUZZER_PASIV) {
        for (uint8_t i = 0; i < 12; i++) {
            tone(BUZZER_PIN, (i % 2) ? 2300 : 2600);
            asteapta(30);
        }
        noTone(BUZZER_PIN);
    }
    else {
        digitalWrite(BUZZER_PIN, HIGH);
        asteapta(300);
        digitalWrite(BUZZER_PIN, LOW);
    }
}

//frecvente mixate rapid care urca
void urale(unsigned int durata) {
    unsigned long start = millis();
    unsigned long t;
    while ((t = millis() - start) < durata) {
        if (BUZZER_PASIV) {
            tone(BUZZER_PIN, baza + random(-350, 700));
            asteapta(random(10, 30));
        }
        else {
            digitalWrite(BUZZER_PIN, HIGH);
            asteapta(40);
            digitalWrite(BUZZER_PIN, LOW);
            asteapta(random(20, 70));
        }
    }
    noTone(BUZZER_PIN);
    digitalWrite(BUZZER_PIN, LOW);
}

void setup() {
    Serial.begin(9600);
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
    randomSeed(analogRead(A5));
    portar.attach(SERVO_PIN);
    miscaPortar();
    calibreazaSenzor();
    fluier();
}

int goluriMarcate = 0;
bool mingeInPoarta = false;

void loop() {
    int d = citesteDistanta();
    
    if (d < prag && !mingeInPoarta) {
        mingeInPoarta = true;
        goluriMarcate++;
        Serial.print(F("GOL! Total: "));
        Serial.println(goluriMarcate);
        urale(2500);
    }
    else if (d >= prag) {
        mingeInPoarta = false;
    }

    asteapta(40);
}