#include <Servo.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>

#define JOY_X A0
#define SERVO_PIN 8
#define ECHO_PIN 6
#define TRIG_PIN 7
#define BUZZER_PIN 4
#define TFT_RST 5
#define TFT_DC 9
#define TFT_CS 10

const int PRAG_GOL_CM = 13;
const int UNGHI_MIN = 30;     //cat se apleaca portarul 
const int UNGHI_MAX = 150; 
const unsigned long TIMP_SUT = 8000;
const uint8_t ROTATIE = 3;

#define NEGRU     0x0000
#define ALB       0xFFFF
#define VERDE     0x0580
#define ROSU      0xD800
#define GALBEN    0xFE00
#define BLEU      0x761C   // Argentina
#define ALBASTRU  0x0132   // Franta
#define ROSU_FRA  0xE1A7

const uint8_t FRA = 0;
const uint8_t ARG = 1;

Adafruit_GC9A01A tft(TFT_CS, TFT_DC, TFT_RST);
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

//ECRAN
void scrieCentrat(const char* text, int cx, int y, uint8_t marime, uint16_t culoare) {
    int latime = strlen(text) * 6 * marime - marime;
    tft.setTextSize(marime);
    tft.setTextColor(culoare);
    tft.setCursor(cx - latime / 2, y);
    tft.print(text);
}

void deseneazaSteag(uint8_t echipa, int x, int y, int w, int h) {
    if (echipa == FRA) {
        int b = w / 3;
        tft.fillRect(x, y, b, h, ALBASTRU);
        tft.fillRect(x + b, y, w - 2 * b, h, ALB);
        tft.fillRect(x + w - b, y, b, h, ROSU_FRA);
    }
    else {
        int b = h / 3;
        tft.fillRect(x, y, w, b, BLEU);
        tft.fillRect(x, y + b, w, h - 2 * b, ALB);
        tft.fillRect(x, y + h - b, w, b, BLEU);
        int cx = x + w / 2, cy = y + h / 2;
        int r = h / 11;

        for (uint8_t i = 0; i < 16; i++) {             // razele
            float a = i * 0.3927;
            tft.drawLine(cx, cy, cx + (int)(cos(a) * r * 1.7), cy + (int)(sin(a) * r * 1.7), GALBEN);
        }

        tft.fillCircle(cx, cy, r, GALBEN);
    }
}

void ecranStart() {
    tft.fillScreen(NEGRU);
    scrieCentrat("PENALTY", 120, 28, 2, GALBEN);
    deseneazaSteag(FRA, 35, 80, 72, 45);
    deseneazaSteag(ARG, 133, 80, 72, 45);
    scrieCentrat("FRA", 71, 135, 2, ALB);
    scrieCentrat("ARG", 169, 135, 2, ALB);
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
    tft.begin();
    tft.setRotation(ROTATIE);
    calibreazaSenzor();
}

void loop() {
    ecranStart();
    asteapta(2000);
    Serial.println(F("Trage!"));
    fluier();
    if (executaSut()) {
        tft.fillScreen(VERDE);
        scrieCentrat("GOL!", 120, 96, 6, ALB);
        urale(2500);
    }
    else {
        tft.fillScreen(ROSU);
        scrieCentrat("RATAT", 120, 99, 5, ALB);
        huiduieli(2000);
    }
}