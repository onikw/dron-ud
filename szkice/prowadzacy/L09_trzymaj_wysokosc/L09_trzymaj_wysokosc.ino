/*
 * ==============================================================
 *  LEKCJA 09: TRZYMAJ WYSOKOŚĆ – REGULATOR PID
 *  Kurs „Inżynieria dronowa” – Uniwersytet Dzieci, zajęcia 4
 *  WERSJA PROWADZĄCEGO (z rozwiązaniami)
 * ==============================================================
 *
 *  CZEGO SIĘ NAUCZYSZ
 *   - Co to jest REGULATOR i SPRZĘŻENIE ZWROTNE.
 *   - Co robią liczby Kp, Ki i Kd.
 *   - Jak dobrać je krok po kroku, patrząc na wykres.
 *
 *  CO MUSI BYĆ PODŁĄCZONE
 *   - Dron na prowadnicy, zasilanie z kabla, USB.
 *   - Kulka (przegub) jest sklejona: dron jeździ tylko w górę i w dół.
 *   - Silniki M1..M4 (piny 18..21), laser patrzy w dół (SDA 6, SCL 7).
 *
 *  JAK TO DZIAŁA
 *   Analogia: PRYSZNIC. Za zimno? Kręcisz kurkiem na ciepło.
 *   Im zimniej, tym mocniej kręcisz. Tak samo dron:
 *
 *     BŁĄD = wysokość zadana − wysokość zmierzona
 *     (dron za nisko -> błąd dodatni -> więcej mocy)
 *
 *     moc = moc_zawisu + Kp·błąd + Ki·suma_błędów + Kd·zmiana_błędu
 *
 *     Kp – „im dalej, tym mocniej”. Główny kurek.
 *     Ki – „ciągle za nisko? dodaję po trochu”. Usuwa stały błąd.
 *     Kd – „zbliżam się szybko? hamuję”. Gasi bujanie.
 *
 *      zadana ---> (+) --błąd--> [ PID ] --moc--> [silniki] --> dron
 *                   ^ (−)                                        |
 *                   +--------------- [laser] <---wysokość--------+
 *
 *   Regulator liczy nową moc przy każdym pomiarze lasera (co 33 ms).
 *   ANTI-WINDUP: suma błędów ma limit SUMA_MAX, żeby się nie „nakręcić”.
 *
 *  BEZPIECZEŃSTWO
 *   - Start ROZBROJONY (czerwona). "u" = uzbrój (zielona).
 *   - "x" albo spacja = STOP. Przycisk BOOT = STOP.
 *   - Automatyczny STOP: brak pomiaru > 200 ms, wysokość > WYSOKOSC_MAX,
 *     lot dłuższy niż CZAS_MAX. Powód pojawia się w Serial Monitorze.
 *   - "h 0" = lądowanie: silniki płynnie zwalniają do zera.
 *   - MAX_MOC to 85%, bo dron unosi się dopiero przy ok. 55%.
 *     Wysokości pilnuje WYSOKOSC_MAX (300 mm) i koniec prowadnicy.
 *
 *  KOMENDY (Serial Monitor, 115200, „Nowa linia”)
 *   u – uzbrój        x – STOP         ? – pokaż nastawy
 *   h 150  – zadana wysokość w mm (najwyżej 200)
 *   p 0.05 – Kp     i 0.0005 – Ki    d 0.5 – Kd
 *   z 55   – moc zawisu w %
 *
 *  ZADANIA
 *   1. Ki = 0, Kd = 0. Zacznij od Kp = 0.02 i zwiększaj.
 *      Kiedy dron zaczyna się bujać? Wybierz trochę mniej.
 *   2. Dodaj Ki do wzoru. Ustaw np. „i 0.0005”. Co się zmienia?
 *   3. Dodaj Kd do wzoru. Ustaw np. „d 0.5”. Co się zmienia?
 *   4. Opisz własnymi słowami, co robi Kp, Ki i Kd.
 *
 *  ROZWIĄZANIE 4 (czego się spodziewać):
 *   Kp za małe – dron wolno dochodzi i wisi trochę za nisko.
 *   Kp za duże – dron buja się w górę i w dół.
 *   Ki – usuwa to „trochę za nisko”, ale za duże daje powolne bujanie.
 *   Kd – hamuje bujanie; za duże – silniki „drżą” (szum lasera).
 */

#include <Wire.h>
#include <VL53L0X.h>

// ================== KONFIGURACJA ==================
// #define TRYB_MOSFET       // albo moduły MOSFET sterowane wprost PWM 20 kHz
#define TRYB_ESC_RC          // regulatory ESC: impuls 1000-2000 us co 20 ms (domyślnie)
                             // Zostaw odkomentowany TYLKO JEDEN tryb!

const int PINY_SILNIKOW[4] = {18, 19, 20, 21};   // M1, M2, M3, M4
const int PIN_STOP = 9;          // przycisk BOOT = STOP awaryjny
const int PIN_SDA = 6;
const int PIN_SCL = 7;
const float MAX_MOC = 85;        // [%] tej mocy program nigdy nie przekroczy
                                 // (dron unosi się dopiero przy ok. 55%)
const float RAMPA = 100;         // [% na sekundę] w locie trzeba szybciej

const int PWM_HZ = 20000;        // TRYB_MOSFET: częstotliwość PWM
const int PWM_BITY = 10;
const int ESC_HZ = 50;           // TRYB_ESC_RC: 50 impulsów na sekundę
const int ESC_BITY = 14;
const int IMPULS_ZERO_US = 1000;  // TRYB_ESC_RC: impuls „stop” (0%)
const int IMPULS_MAX_US = 2000;   // TRYB_ESC_RC: impuls „pełny gaz” (100%)
const unsigned long CZAS_STARTU_ESC_MS = 3000;  // tyle ESC dostają „stop”, zanim wolno uzbroić

// Zabezpieczenia
const int WYSOKOSC_MAX = 300;            // [mm] wyżej = STOP
const unsigned long CZAS_MAX = 60000;    // [ms] najdłuższy lot (60 s)
const unsigned long BRAK_POMIARU_MS = 200;
const int WYSOKOSC_ZIEMI = 60;           // [mm] zadana niżej = lądujemy
const float SUMA_MAX = 10000;            // limit sumy błędów (anti-windup)

// Nastawy na start (zmieniasz je komendami)
float zadana_mm = 150;
float moc_zawisu = 50;           // [%] moc, przy której dron prawie wisi (znajdź swoją!)
// ROZWIĄZANIE 1: przykładowe nastawy (dobierz na swoim dronie!)
float Kp = 0.05;
float Ki = 0;
float Kd = 0;
// ==================================================

#if defined(TRYB_MOSFET) && defined(TRYB_ESC_RC)
#error "Wybierz tylko jeden tryb: TRYB_MOSFET albo TRYB_ESC_RC"
#endif

// ================== SILNIKI I BEZPIECZEŃSTWO ==================
// Ta część jest taka sama we wszystkich lekcjach z silnikami.

bool uzbrojony = false;                 // false = silniki zablokowane
float moc_zadana[4] = {0, 0, 0, 0};     // [%] do tej mocy dążymy
float moc_teraz[4] = {0, 0, 0, 0};      // [%] tyle jest teraz (po rampie)
unsigned long czas_rampy = 0;
unsigned long czas_zera = 0;           // od kiedy ESC dostają „stop”

// Dioda: czerwona = rozbrojony, zielona = uzbrojony.
void pokazStan() {
#ifdef RGB_BUILTIN
  if (uzbrojony) rgbLedWrite(RGB_BUILTIN, 0, 30, 0);
  else rgbLedWrite(RGB_BUILTIN, 30, 0, 0);
#else
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, uzbrojony ? HIGH : LOW);
#endif
}

// Pierwsza rzecz w setup(): wszystkie piny silników na 0.
void silnikiNaZero() {
  for (int i = 0; i < 4; i++) {
    pinMode(PINY_SILNIKOW[i], OUTPUT);
    digitalWrite(PINY_SILNIKOW[i], LOW);
  }
}

// Wysyła moc [%] na silnik nr 0..3 (to M1..M4).
void wyslijMoc(int nr, float moc) {
  if (!uzbrojony) moc = 0;
  moc = constrain(moc, 0, MAX_MOC);
#ifdef TRYB_ESC_RC
  // 0% = IMPULS_ZERO_US (1000 us), 100% = IMPULS_MAX_US (2000 us)
  float impuls_us = IMPULS_ZERO_US + moc / 100.0 * (IMPULS_MAX_US - IMPULS_ZERO_US);
  uint32_t wypelnienie = impuls_us * ESC_HZ * (1 << ESC_BITY) / 1000000.0;
#else
  uint32_t wypelnienie = moc / 100.0 * ((1 << PWM_BITY) - 1);
#endif
  // Wysyłamy tylko zmianę. Ciągłe nadpisywanie tej samej wartości
  // (tysiące razy na sekundę) potrafi zaburzyć impulsy dla ESC.
  static uint32_t wyslane[4] = {UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX};
  if (wypelnienie == wyslane[nr]) return;
  wyslane[nr] = wypelnienie;
  ledcWrite(PINY_SILNIKOW[nr], wypelnienie);
}

// Włącza PWM sprzętowy (LEDC) na pinach silników, z mocą 0.
void silnikiStart() {
  for (int i = 0; i < 4; i++) {
#ifdef TRYB_ESC_RC
    ledcAttach(PINY_SILNIKOW[i], ESC_HZ, ESC_BITY);
#else
    ledcAttach(PINY_SILNIKOW[i], PWM_HZ, PWM_BITY);
#endif
    wyslijMoc(i, 0);
  }
  pinMode(PIN_STOP, INPUT_PULLUP);
  czas_rampy = millis();
  czas_zera = millis();
  pokazStan();
}

// RAMPA: moc zmienia się najwyżej o RAMPA % na sekundę.
void rampa() {
  float dt = (millis() - czas_rampy) / 1000.0;
  czas_rampy = millis();
  float krok = RAMPA * dt;
  for (int i = 0; i < 4; i++) {
    float cel = uzbrojony ? constrain(moc_zadana[i], 0, MAX_MOC) : 0;
    if (moc_teraz[i] < cel) moc_teraz[i] = min(moc_teraz[i] + krok, cel);
    else moc_teraz[i] = max(moc_teraz[i] - krok, cel);
    wyslijMoc(i, moc_teraz[i]);
  }
}

void ustawWszystkie(float moc) {
  for (int i = 0; i < 4; i++) moc_zadana[i] = constrain(moc, 0, MAX_MOC);
}

// ESC uzbraja się dopiero, gdy przez chwilę dostaje „stop”.
// Dlatego po starcie i po każdym STOP czekamy CZAS_STARTU_ESC_MS.
void uzbroj() {
  if (millis() - czas_zera < CZAS_STARTU_ESC_MS) {
    Serial.println("Chwila! ESC się uruchamiają. Wpisz u za 3 sekundy.");
    return;
  }
  uzbrojony = true;
  Serial.println("UZBROJONY! Uwaga na śmigła.");
  pokazStan();
}

// STOP: od razu wyłącza wszystkie silniki i mówi dlaczego.
void stop(String powod) {
  uzbrojony = false;
  for (int i = 0; i < 4; i++) {
    moc_zadana[i] = 0;
    moc_teraz[i] = 0;
    wyslijMoc(i, 0);
  }
  czas_zera = millis();
  Serial.println("STOP! Powód: " + powod);
  pokazStan();
}

void sprawdzPrzycisk() {
  if (uzbrojony && digitalRead(PIN_STOP) == LOW) stop("przycisk BOOT");
}

// ================== KOMENDY Z SERIAL MONITORA ==================
// Ta sama funkcja we wszystkich lekcjach. Czyta linię, np. "p 0.05":
// litera trafia do komenda, liczba do komenda_liczba.
// Sama liczba (np. "40") to komenda 'm'. "x" i spacja działają od razu.
char komenda = 0;
float komenda_liczba = 0;
String linia = "";

bool czytajKomende() {
  while (Serial.available() > 0) {
    char znak = Serial.read();
    if (linia.length() == 0 && (znak == 'x' || znak == 'X' || znak == ' ')) {
      komenda = 'x';
      return true;
    }
    if (znak == '\n' || znak == '\r') {
      if (linia.length() == 0) continue;
      komenda = linia.charAt(0);
      if (isDigit(komenda)) {
        komenda = 'm';
        komenda_liczba = linia.toFloat();
      } else {
        komenda_liczba = linia.substring(1).toFloat();
      }
      linia = "";
      return true;
    }
    linia += znak;
  }
  return false;
}

// ================== LASER ==================
VL53L0X laser;
float wysokosc_mm = 0;
unsigned long czas_pomiaru = 0;          // kiedy był ostatni dobry pomiar

bool laserStart() {
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000);   // 100 kHz: kabel I2C ma ok. 50 cm, więc wolniej i pewniej
  Wire.setTimeOut(50);     // nie czekaj w nieskończoność, gdy czujnik milczy
  laser.setTimeout(500);
  if (!laser.init()) return false;
  laser.setMeasurementTimingBudget(33000);   // 33 ms na jeden pomiar (w mikrosekundach)
  laser.startContinuous();                   // mierz bez przerwy
  return true;
}

// Czy czujnik ma już nowy pomiar? Pytamy rejestr przerwania w czujniku,
// więc program nie stoi i nie czeka na pomiar.
bool pomiarGotowy() {
  return (laser.readReg(VL53L0X::RESULT_INTERRUPT_STATUS) & 0x07) != 0;
}

// Czy pomiar jest dobry? VL53L0X daje ok. 8190 mm, gdy nic nie widzi,
// a 65535, gdy nie odpowiedział na czas.
bool dobryPomiar(int mm) {
  return !laser.timeoutOccurred() && mm < 8000;
}

// ================== REGULATOR ==================
float suma_bledow = 0;
float poprzedni_blad = 0;
bool pierwszy_krok = true;
unsigned long czas_uzbrojenia = 0;

void regulator() {
  if (!uzbrojony) return;
  if (zadana_mm < WYSOKOSC_ZIEMI) {      // lądowanie: silniki płynnie do 0
    ustawWszystkie(0);
    suma_bledow = 0;
    pierwszy_krok = true;
    return;
  }
  float blad = zadana_mm - wysokosc_mm;
  if (pierwszy_krok) {
    poprzedni_blad = blad;
    pierwszy_krok = false;
  }
  suma_bledow = constrain(suma_bledow + blad, -SUMA_MAX, SUMA_MAX);
  float zmiana_bledu = blad - poprzedni_blad;
  poprzedni_blad = blad;

  // ROZWIĄZANIE 2 i 3: pełny wzór PID
  float moc = moc_zawisu + Kp * blad + Ki * suma_bledow + Kd * zmiana_bledu;
  ustawWszystkie(moc);   // ustawWszystkie pilnuje zakresu 0..MAX_MOC
}

// Automatyczny STOP, gdy coś jest nie tak.
void bezpieczenstwo() {
  if (!uzbrojony) return;
  if (millis() - czas_pomiaru > BRAK_POMIARU_MS) stop("brak pomiaru z lasera dłużej niż 200 ms");
  else if (wysokosc_mm > WYSOKOSC_MAX) stop("za wysoko (powyżej WYSOKOSC_MAX)");
  else if (millis() - czas_uzbrojenia > CZAS_MAX) stop("minął CZAS_MAX lotu");
}

void wypiszNastawy() {
  Serial.println("zadana_mm=" + String(zadana_mm) + "  moc_zawisu=" + String(moc_zawisu) +
                 "  Kp=" + String(Kp, 4) + "  Ki=" + String(Ki, 4) + "  Kd=" + String(Kd, 4));
}

// ================== PROGRAM LEKCJI ==================
void obsluzKomende() {
  if (komenda == 'x') {
    stop("komenda x");
  } else if (komenda == 'u') {
    if (millis() - czas_pomiaru > BRAK_POMIARU_MS) {
      Serial.println("Nie uzbrajam: brak pomiaru z lasera.");
      return;
    }
    suma_bledow = 0;
    pierwszy_krok = true;
    czas_uzbrojenia = millis();
    uzbroj();
  } else if (komenda == 'h') {
    float nowa = constrain(komenda_liczba, 0, WYSOKOSC_MAX - 100);
    poprzedni_blad += nowa - zadana_mm;  // żeby Kd nie „szarpnął” przy zmianie
    zadana_mm = nowa;
  } else if (komenda == 'p') {
    Kp = komenda_liczba;
  } else if (komenda == 'i') {
    Ki = komenda_liczba;
  } else if (komenda == 'd') {
    Kd = komenda_liczba;
  } else if (komenda == 'z') {
    moc_zawisu = constrain(komenda_liczba, 0, MAX_MOC);
  } else if (komenda != '?') {
    Serial.println("Znam komendy: u, x, h, p, i, d, z, ?");
  }
  wypiszNastawy();
}

void setup() {
  silnikiNaZero();           // NAJPIERW silniki na 0!
  silnikiStart();            // od razu impulsy „stop” – ESC się uzbrajają
  Serial.begin(115200);
  delay(1000);
  while (!laserStart()) {
    Serial.println("Nie widzę lasera! Uruchom skaner L02. Widzi 0x29? To może być inny model czujnika – zawołaj prowadzącego.");
    delay(2000);
  }
  Serial.println("L09: trzymaj wysokość. Wpisz u, potem h 150.");
  wypiszNastawy();
}

void loop() {
  if (czytajKomende()) obsluzKomende();
  sprawdzPrzycisk();

  if (pomiarGotowy()) {                  // nowy pomiar = jeden krok regulatora
    int mm = laser.readRangeContinuousMillimeters();
    if (dobryPomiar(mm)) {
      wysokosc_mm = mm;
      czas_pomiaru = millis();
      regulator();
      Serial.print("zadana:");
      Serial.print(zadana_mm);
      Serial.print(",wysokosc:");
      Serial.print(wysokosc_mm);
      Serial.print(",moc_x2:");          // moc × 2, żeby była obok milimetrów
      Serial.print(moc_teraz[0] * 2);
      Serial.print(",Kp:");              // nastawy – żeby zawsze było widać, jakie są
      Serial.print(Kp, 4);               // (na Plotterze to płaskie linie przy zerze)
      Serial.print(",Ki:");
      Serial.print(Ki, 4);
      Serial.print(",Kd:");
      Serial.println(Kd, 4);
    }
  }

  bezpieczenstwo();
  rampa();
}
