#include <Servo.h>

#define JOY_X A0
#define SERVO_PIN 8
#define ECHO_PIN 6
#define TRIG_PIN 7
#define BUZZER_PIN 4

const int PRAG_GOL_CM = 13;
const int UNGHI_MIN = 30;     //cat se apleaca portarul 
const int UNGHI_MAX = 150; 
const unsigned long TIMP_SUT = 8000;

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
    for (uint8_t i = 0; i < 12; i++) {
        tone(BUZZER_PIN, (i % 2) ? 2300 : 2600);
        asteapta(30);
    }
    noTone(BUZZER_PIN);
}

//frecvente mixate rapid care urca
void urale(unsigned int durata) {
    unsigned long start = millis();
    unsigned long t;
    while ((t = millis() - start) < durata) {
        int baza = 700 + (int)min(t, 1000UL);
        tone(BUZZER_PIN, baza + random(-350, 700));
        asteapta(random(10, 30));
    }
    noTone(BUZZER_PIN);
}

void huiduieli(unsigned int durata) {
    unsigned long start = millis();
    unsigned long t;
    while ((t = millis() - start) < durata) {
        int baza = 260 - (int)(t * 120UL / durata);
        tone(BUZZER_PIN, baza + random(-18, 19));
        asteapta(25);
    }
    noTone(BUZZER_PIN);
}

void fanfara() {
    static const int note[]   = {523, 523, 523, 698, 880, 784, 880, 1047};
    static const int durate[] = {130, 130, 130, 350, 350, 180, 180, 700};
    for (uint8_t i = 0; i < 8; i++) {
        tone(BUZZER_PIN, note[i]);
        asteapta(durate[i]);
        noTone(BUZZER_PIN);
        asteapta(40);
    }
}

//pentru executarea sutului - true=gol : false=a expirat timpul=>RATARE
bool executaSut() {
    uint8_t confirmari = 0;
    unsigned long start = millis();

    while (millis() - start < TIMP_SUT) {
        if (citesteDistanta() < prag) {
            confirmari++;
        }
        else {
            confirmari = 0;
        }

        if (confirmari >= 2) {
            return true;
        }
        asteapta(25);
    }

    return false;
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
    fanfara();
}

void loop() {
    asteapta(2000);
    Serial.println(F("Trage!"));
    fluier();
    if (executaSut()) {
        Serial.println(F("   GOL!"));
        urale(2500);
    }
    else {
        Serial.println(F("   RATAT!"));
        huiduieli(2000);
    }
}