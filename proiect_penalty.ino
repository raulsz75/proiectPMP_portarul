#include <Servo.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>

#define JOY_X A0
#define JOY_SW 2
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
#define GRI       0x4208

const uint8_t FRA = 0;
const uint8_t ARG = 1;
const uint8_t PRIMA_ECHIPA = FRA;

struct Jucator {
    char nume[20];
    uint8_t numar;
};

const uint8_t NR_JUCATORI = 6;
const Jucator JUCATORI[2][NR_JUCATORI] = {
  { {"MBAPPE", 10}, {"COMAN", 20}, {"TCHOUAMENI", 8},
    {"KOLO MUANI", 12}, {"THURAM", 26}, {"CAMAVINGA", 25} },
  { {"MESSI", 10}, {"DYBALA", 21}, {"PAREDES", 5},
    {"MONTIEL", 4}, {"LAUTARO", 22}, {"ENZO", 24} }
};
const uint8_t SUTURI_NORMALE = 5;

Adafruit_GC9A01A tft(TFT_CS, TFT_DC, TFT_RST);
Servo portar;

int ultimulUnghi = -100;
int prag = PRAG_GOL_CM;
uint8_t goluri[2];
uint8_t suturi[2];
uint8_t rezultate[2];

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

void scrieNumar(int valoare, int cx, int y, uint8_t marime, uint16_t culoare) {
    char text[7];
    itoa(valoare, text, 10);
    scrieCentrat(text, cx, y, marime, culoare);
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

void deseneazaBuline(uint8_t echipa, int cx, int y) {
    for (uint8_t i = 0; i < SUTURI_NORMALE; i++) {
        int x = cx + (i - 2) * 15;
        if (i < suturi[echipa]) {
            tft.fillCircle(x, y, 5, bitRead(rezultate[echipa], i) ? VERDE : ROSU);
        }
        else {
            tft.drawCircle(x, y, 5, GRI);
        }
    }
}

void ecranScor() {
    tft.fillScreen(NEGRU);
    scrieCentrat("PENALTY", 120, 28, 2, GALBEN);
    deseneazaSteag(FRA, 35, 58, 72, 45);
    deseneazaSteag(ARG, 133, 58, 72, 45);
    scrieCentrat("FRA", 71, 110, 2, ALB);
    scrieCentrat("ARG", 169, 110, 2, ALB);
    scrieNumar(goluri[FRA], 71, 135, 5, ALB);
    scrieNumar(goluri[ARG], 169, 135, 5, ALB);
    scrieCentrat("-", 120, 135, 5, ALB);
    deseneazaBuline(FRA, 71, 190);
    deseneazaBuline(ARG, 169, 190);
}

void ecranJucator(uint8_t echipa) {
    const Jucator &j = JUCATORI[echipa][suturi[echipa] % NR_JUCATORI];
    tft.fillScreen(NEGRU);
    deseneazaSteag(echipa, 90, 22, 60, 38);
    scrieCentrat(j.nume, 120, 78, strlen(j.nume) <= 7 ? 4 : 3, ALB);
    scrieNumar(j.numar, 120, 122, 7, echipa == FRA ? ROSU_FRA : BLEU);
    Serial.print(j.nume);
    Serial.print(' ');
    Serial.println(j.numar);
}

const int BARA_X = 60, BARA_Y = 192, BARA_W = 120, BARA_H = 10;

void mesajJos(const char *text, uint16_t culoare) {
    tft.fillRect(48, 188, 144, 20, NEGRU);
    scrieCentrat(text, 120, 191, 2, culoare);
}

int8_t castigator() {
    if (suturi[0] <= SUTURI_NORMALE && suturi[1] <= SUTURI_NORMALE) {
        uint8_t ramase0 = SUTURI_NORMALE - suturi[0];
        uint8_t ramase1 = SUTURI_NORMALE - suturi[1];

        if (goluri[0] > goluri[1] + ramase1) {
            return 0;
        }

        if (goluri[1] > goluri[0] + ramase0) {
            return 1;
        }
    }
    else if (suturi[0] == suturi[1] && goluri[0] != goluri[1]) {
        return goluri[0] > goluri[1] ? 0 : 1;
    }

    return -1;
}

//pentru executarea sutului - true=gol : false=a expirat timpul=>RATARE
bool executaSut() {
    tft.fillRect(48, 188, 144, 20, NEGRU);
    tft.fillRect(BARA_X, BARA_Y, BARA_W, BARA_H, VERDE);
    int latimeBara = BARA_W;
    uint8_t confirmari = 0;
    unsigned long start = millis();
    unsigned long ultimaCitire = 0;
    unsigned long t;

    while ((t = millis() - start) < TIMP_SUT) {
        miscaPortar();

        if (millis() - ultimaCitire >= 25) {
            ultimaCitire = millis();
            if (citesteDistanta() < prag) {
                confirmari++;
            }
            else {
                confirmari = 0;
            }

            if (confirmari >= 2) {
                return true;
            }
        }

        int noua = BARA_W - (int)(t * BARA_W / TIMP_SUT);
        if (noua < latimeBara) {
            tft.fillRect(BARA_X + noua, BARA_Y, latimeBara - noua, BARA_H, NEGRU);
            latimeBara = noua;
        }
    }

    return false;
}

//sa nu se dea start cat timp mingea e in poarta
void asteaptaPoartaGoala() {
    uint8_t libere = 0;
    bool avertizat = false;

    while (libere < 5) {
        if (citesteDistanta() >= prag) {
            libere++;
        }
        else {
            libere = 0;
            if (!avertizat) {
                avertizat = true;
                mesajJos("SCOATE MINGEA", GALBEN);
            }
        }
        asteapta(50);
    }
}

void joacaMeci() {
    for (uint8_t e = 0; e < 2; e++) {
        goluri[e] = 0;
        suturi[e] = 0;
        rezultate[e] = 0;
    }

    ecranScor();
    calibreazaSenzor();
    asteapta(2500);
    uint8_t echipa = PRIMA_ECHIPA;
    int8_t campioana = -1;

    while (campioana < 0) {
        ecranJucator(echipa);
        asteapta(1500);
        asteaptaPoartaGoala();
        fluier();
        bool gol = executaSut();

        if (gol) {
            tft.fillScreen(VERDE);
            scrieCentrat("GOL!", 120, 96, 6, ALB);
            goluri[echipa]++;
            if (suturi[echipa] < 8) {
                bitSet(rezultate[echipa], suturi[echipa]);
            }
            Serial.println(F("   GOL"));
            urale(2500);
        }
        else {
            tft.fillScreen(ROSU);
            scrieCentrat("RATAT", 120, 99, 5, ALB);
            Serial.println(F("   RATAT"));
            huiduieli(2000);
        }

        suturi[echipa]++;

        Serial.print(F("  FRA "));
        Serial.print(goluri[FRA]);
        Serial.print(F(" - "));
        Serial.print(goluri[ARG]);
        Serial.println(F(" ARG"));

        ecranScor();
        asteapta(2500);
        campioana = castigator();
        echipa = 1 - echipa;
    }

    deseneazaSteag(campioana, 0, 0, 240, 240);
    Serial.println(campioana == FRA ? F("CASTIGA FRANTA") : F("CASTIGA ARGENTINA"));
    fanfara();
    urale(3000);
}

void setup() {
    Serial.begin(9600);
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
    pinMode(JOY_SW, INPUT_PULLUP);
    randomSeed(analogRead(A5));
    portar.attach(SERVO_PIN);
    miscaPortar();
    tft.begin();
    tft.setRotation(ROTATIE);
}

void loop() {
    joacaMeci();
    while (digitalRead(JOY_SW) == HIGH) {
        asteapta(20);
    }
}