/*
 * ==============================================================
 *  TEST DRONA – narzędzie dla prowadzącego
 *  Kurs „Inżynieria dronowa” – Uniwersytet Dzieci
 * ==============================================================
 *
 *  CO ROBI
 *   1. Skanuje magistralę I2C i uruchamia czujniki:
 *      VL53L0X (0x29) i MPU6050 (0x68). Wypisuje OK albo BŁĄD.
 *   2. Cały czas wypisuje pomiary (Serial Monitor albo Plotter):
 *      laser_mm, ax/ay/az [g], gx/gy/gz [°/s] oraz moc M1..M4 [%].
 *   3. Po komendzie "t" odpala silniki PO KOLEI:
 *      M1: 0% -> 40% -> 0%, przerwa, M2: ..., M3: ..., M4: ...
 *   4. Komenda "m" trzyma wybrany silnik (albo wszystkie) na stałej
 *      mocy – wtedy można spokojnie mierzyć napięcie i prąd.
 *   5. Komenda "w" mierzy, jak silniki trzęsą czujnikiem MPU6050
 *      (test wibracji, opis niżej).
 *
 *  BEZPIECZEŃSTWO
 *   - Moc nigdy nie przekracza MOC_TESTU (40%) – także w komendzie m.
 *     Pierwszy raz rób test BEZ ŚMIGIEŁ.
 *   - Start ROZBROJONY (czerwona dioda). "u" = uzbrój (zielona).
 *   - "x" albo spacja = STOP. Przycisk BOOT = STOP.
 *
 *  KOMENDY (Serial Monitor, 115200, „Nowa linia”)
 *   u – uzbrój         t – test silników po kolei
 *   x – STOP           s – ponowny skan I2C i start czujników
 *   m 3 30 – silnik M3 na 30% (do x albo m 3 0)
 *   m 0 30 – WSZYSTKIE silniki na 30% (test zasilania)
 *   f 1000 – zmień częstotliwość PWM (tylko TRYB_MOSFET, gdy rozbrojony)
 *   w – test wibracji MPU6050 (ok. 1,5 minuty, x przerywa)
 *   d 3 – filtr dolnoprzepustowy MPU6050 (DLPF): 0 = brak (260 Hz),
 *         1 = 184, 2 = 94, 3 = 44, 4 = 21, 5 = 10, 6 = 5 Hz
 *
 *  TEST WIBRACJI (komenda w) – dron na prowadnicy, ze śmigłami
 *   Mierzy kolejno: spokój (silniki stoją), potem M1, M2, M3, M4
 *   i wszystkie razem, każdy na mocach z POZIOMY_WIBRACJI (10–40%).
 *   W każdym kroku czyta MPU6050 najszybciej, jak się da (ok. 400–500
 *   razy na sekundę), i liczy ODCHYLENIE STANDARDOWE: jak bardzo
 *   odczyty skaczą wokół średniej. Grawitacja nie przeszkadza –
 *   jest stała, więc nie zmienia odchylenia.
 *   Kolumny: akcX/Y/Z [g], żyroX/Y/Z [°/s], przester = ile razy czujnik
 *   doszedł do końca zakresu (±2 g / ±250 °/s), Hz = próbek na sekundę.
 *   Ocena (z największego akcX/Y/Z):
 *     OK    – poniżej AKC_DOBRZE_G (0,3 g)
 *     UWAGA – od 0,3 do AKC_ZLE_G (1 g)
 *     ŹLE   – powyżej 1 g albo jakiekolwiek przesterowanie
 *   Jak czytać: porównaj z wierszem „spokój”. Rezonans to skok przy
 *   jednej mocy (np. 20% dużo gorzej niż 10% i 30%). Jeden silnik dużo
 *   gorszy od reszty -> wygięty wał, uszkodzone albo źle osadzone
 *   śmigło. Zła ocena przy wszystkich -> mocowanie czujnika (piankowa
 *   taśma dwustronna, luźne przewody nie ciągną za płytkę).
 *   Uwaga: wibracje od śmigieł mają setki Hz, a my mierzymy ok. 400–500
 *   razy na sekundę. Kształtu drgań nie zobaczymy, ale ich siłę – tak.
 *
 *  SILNIK RUSZA DOPIERO PRZY 100%?
 *   Szkic jest w TRYB_MOSFET, a na dronie są regulatory RC (nasze
 *   mini ESC 1S 10A są RC). Przy 100% sygnał jest stale włączony
 *   i tylko wtedy ESC coś rozumie. Włącz TRYB_ESC_RC.
 *   Moduły MOSFET bez procesora: zostaw TRYB_MOSFET i próbuj
 *   f 1000, f 500, f 200 (gdy nie nadążają za 20 kHz).
 *
 *  ZASILANIE ESC WŁĄCZAJ PO ESP
 *   Nasze mini ESC (wejście 50 Hz, 1000–2000 us) same ustalają zero
 *   z sygnału, który widzą przy włączeniu zasilania. Kolejność:
 *   USB i działający program (ESP wysyła 1000 us = zero),
 *   dopiero potem zasilanie ESC. ESC nie kalibrujemy ręcznie.
 *   Program pozwala uzbroić dopiero po CZAS_STARTU_ESC_MS „stopu”.
 *
 *  SILNIK „ODPUSZCZA” ALBO NIE RUSZA ZE ŚMIGŁEM? (diagnoza)
 *   1. m 3 30 na każdym silniku osobno. Bez śmigła działa, ze śmigłem
 *      nie? Zmierz napięcie na B+/B− tego ESC w chwili startu.
 *      Spada poniżej ok. 3,5 V -> ESC się resetuje i (ochrona startu)
 *      nie ruszy, dopóki nie dostanie „stop”. Winne zasilanie/przewody.
 *   2. m 0 30 (wszystkie naraz). Pojedynczo działa, razem nie?
 *      -> za słaba przetwornica albo za cienkie przewody zasilania.
 *   3. Jeden kanał nie działa nigdy: zamień przewody sygnałowe dwóch
 *      kanałów. Problem idzie za pinem -> ESP/przewód, zostaje
 *      przy silniku -> ESC albo silnik.
 *
 *  PODŁĄCZENIE
 *   I2C: SDA pin 6, SCL pin 7 (kabel z drona).
 *   ESC: M1..M4 na pinach 18, 19, 20, 21.
 *   Biblioteka „VL53L0X” od Pololu.
 */

#include <Wire.h>
#include <VL53L0X.h>

// ================== KONFIGURACJA ==================
// #define TRYB_MOSFET       // albo moduły MOSFET sterowane wprost PWM 20 kHz
#define TRYB_ESC_RC          // regulatory ESC: impuls 1000-2000 us co 20 ms (domyślnie)
                             // Zostaw odkomentowany TYLKO JEDEN tryb!

const int PIN_SDA = 6;
const int PIN_SCL = 7;
const int PINY_SILNIKOW[4] = {18, 19, 20, 21};   // M1, M2, M3, M4
const int PIN_STOP = 9;          // przycisk BOOT = STOP awaryjny

const float MOC_TESTU = 80;      // [%] górny limit mocy (test t i komenda m)
const int CZAS_W_GORE_MS = 4000; // rozpędzanie 0 -> MOC_TESTU
const int CZAS_NA_GORZE_MS = 500;// ile trzyma najwyższą moc
const int CZAS_W_DOL_MS = 4000;  // zwalnianie MOC_TESTU -> 0
const int PRZERWA_MS = 1500;     // przerwa przed kolejnym silnikiem
const int CO_ILE_MS = 50;        // jak często wypisywać pomiary

int pwm_hz = 20000;              // TRYB_MOSFET: częstotliwość PWM (zmiana na żywo: f 1000)
const int PWM_BITY = 10;
const int ESC_HZ = 50;           // TRYB_ESC_RC: 50 impulsów na sekundę
const int ESC_BITY = 14;
const int IMPULS_ZERO_US = 1000;  // TRYB_ESC_RC: impuls „stop” (0%)
const int IMPULS_MAX_US = 2000;   // TRYB_ESC_RC: impuls „pełny gaz” (100%)
const unsigned long CZAS_STARTU_ESC_MS = 3000;  // tyle ESC dostają „stop”, zanim wolno uzbroić
const float RAMPA_M = 40;         // [% na sekundę] jak szybko komenda m zmienia moc

// Test wibracji (komenda w)
const int POZIOMY_WIBRACJI[] = {10, 20, 30, 40};   // [%] moce do sprawdzenia
const int ILE_POZIOMOW = 4;
const int CZAS_USTALANIA_MS = 1000;        // po zmianie mocy czekamy, aż obroty się ustalą
const int CZAS_POMIARU_WIBRACJI_MS = 1500; // tyle trwa pomiar w jednym kroku
const float AKC_DOBRZE_G = 0.3;            // [g] poniżej – spokojnie
const float AKC_ZLE_G = 1.0;               // [g] powyżej – za mocno trzęsie
// ==================================================

#if defined(TRYB_MOSFET) && defined(TRYB_ESC_RC)
#error "Wybierz tylko jeden tryb: TRYB_MOSFET albo TRYB_ESC_RC"
#endif

const int ADRES_MPU = 0x68;
const float LSB_NA_G = 16384.0;   // zakres ±2 g
const float LSB_NA_ST = 131.0;    // zakres ±250 °/s

VL53L0X laser;
bool laser_ok = false;
bool mpu_ok = false;
int laser_mm = 0;                 // 0 = brak dobrego pomiaru
float akc[3] = {0, 0, 0};         // [g]
float zyro[3] = {0, 0, 0};        // [°/s]
int dlpf = 0;                     // filtr MPU6050 (rejestr CONFIG 0x1A), 0 = brak
bool cichy = false;               // true = test wibracji, nie wypisujemy pomiarów co 50 ms

// Wynik ostatniego pomiaru wibracji
float wib_odch[6];                // odchylenie standardowe: akc X,Y,Z [g], żyro X,Y,Z [°/s]
long wib_przester = 0;            // ile odczytów doszło do końca zakresu czujnika
int wib_hz = 0;                   // ile odczytów na sekundę

bool uzbrojony = false;
float moc[4] = {0, 0, 0, 0};      // [%] tyle jest teraz
float moc_zadana[4] = {0, 0, 0, 0};  // [%] cel dla komendy m
unsigned long czas_zera = 0;      // od kiedy ESC dostają „stop”
unsigned long czas_rampy = 0;
unsigned long czas_wypisu = 0;

// ================== SILNIKI ==================
void silnikiNaZero() {
  for (int i = 0; i < 4; i++) {
    pinMode(PINY_SILNIKOW[i], OUTPUT);
    digitalWrite(PINY_SILNIKOW[i], LOW);
  }
}

void pokazStan() {
#ifdef RGB_BUILTIN
  if (uzbrojony) rgbLedWrite(RGB_BUILTIN, 0, 30, 0);
  else rgbLedWrite(RGB_BUILTIN, 30, 0, 0);
#endif
}

void wyslijMoc(int nr, float m) {
  if (!uzbrojony) m = 0;
  m = constrain(m, 0, MOC_TESTU);
  moc[nr] = m;
#ifdef TRYB_ESC_RC
  // 0% = IMPULS_ZERO_US (1000 us), 100% = IMPULS_MAX_US (2000 us)
  float impuls_us = IMPULS_ZERO_US + m / 100.0 * (IMPULS_MAX_US - IMPULS_ZERO_US);
  uint32_t wypelnienie = impuls_us * ESC_HZ * (1 << ESC_BITY) / 1000000.0;
#else
  uint32_t wypelnienie = m / 100.0 * ((1 << PWM_BITY) - 1);
#endif
  // Wysyłamy tylko zmianę. Ciągłe nadpisywanie tej samej wartości
  // (tysiące razy na sekundę) potrafi zaburzyć impulsy dla ESC.
  static uint32_t wyslane[4] = {UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX};
  if (wypelnienie == wyslane[nr]) return;
  wyslane[nr] = wypelnienie;
  ledcWrite(PINY_SILNIKOW[nr], wypelnienie);
}

void silnikiStart() {
  for (int i = 0; i < 4; i++) {
#ifdef TRYB_ESC_RC
    ledcAttach(PINY_SILNIKOW[i], ESC_HZ, ESC_BITY);
#else
    ledcAttach(PINY_SILNIKOW[i], pwm_hz, PWM_BITY);
#endif
    wyslijMoc(i, 0);
  }
  pinMode(PIN_STOP, INPUT_PULLUP);
  czas_zera = millis();
  pokazStan();
}

void stop(String powod) {
  uzbrojony = false;
  for (int i = 0; i < 4; i++) {
    moc_zadana[i] = 0;
    wyslijMoc(i, 0);
  }
  czas_zera = millis();
  Serial.println("STOP! Powód: " + powod);
  pokazStan();
}

// ================== CZUJNIKI ==================
void skanujI2C() {
  Serial.println("Skan I2C:");
  int ile = 0;
  for (int adres = 1; adres < 127; adres++) {
    Wire.beginTransmission(adres);
    if (Wire.endTransmission() == 0) {
      Serial.print("  0x");
      if (adres < 16) Serial.print("0");
      Serial.print(adres, HEX);
      if (adres == 0x29) Serial.print("  VL53L0X (laser)");
      if (adres == 0x68 || adres == 0x69) Serial.print("  MPU6050");
      Serial.println();
      ile++;
    }
  }
  if (ile == 0) Serial.println("  nic! Sprawdź kabel: SDA pin 6, SCL pin 7, 3V3, GND.");
}

void zapiszMPU(byte rejestr, byte wartosc) {
  Wire.beginTransmission(ADRES_MPU);
  Wire.write(rejestr);
  Wire.write(wartosc);
  Wire.endTransmission();
}

void startCzujnikow() {
  skanujI2C();

  laser.setTimeout(500);
  laser_ok = laser.init();
  if (laser_ok) {
    laser.setMeasurementTimingBudget(33000);
    laser.startContinuous();
  }
  Serial.println(laser_ok ? "VL53L0X: OK" : "VL53L0X: BŁĄD (brak odpowiedzi)");

  Wire.beginTransmission(ADRES_MPU);
  Wire.write(0x75);                          // WHO_AM_I
  mpu_ok = Wire.endTransmission(false) == 0 && Wire.requestFrom(ADRES_MPU, 1) == 1;
  byte kto = mpu_ok ? Wire.read() : 0;
  if (mpu_ok) {
    zapiszMPU(0x6B, 0);                      // obudź czujnik
    zapiszMPU(0x1A, dlpf);                   // filtr dolnoprzepustowy (DLPF)
  }
  Serial.print(mpu_ok ? "MPU6050: OK, WHO_AM_I = 0x" : "MPU6050: BŁĄD (brak odpowiedzi)");
  if (mpu_ok) Serial.print(kto, HEX);
  Serial.println();
}

void czytajLaser() {
  if (!laser_ok) return;
  if ((laser.readReg(VL53L0X::RESULT_INTERRUPT_STATUS) & 0x07) == 0) return;
  int mm = laser.readRangeContinuousMillimeters();
  laser_mm = (!laser.timeoutOccurred() && mm < 8000) ? mm : 0;
}

// Czyta 14 bajtów od rejestru 0x3B: akc X,Y,Z, temperatura, żyro X,Y,Z.
bool czytajSurowe(int16_t s[7]) {
  Wire.beginTransmission(ADRES_MPU);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(ADRES_MPU, 14) != 14) return false;
  for (int i = 0; i < 7; i++) {
    int starszy = Wire.read();               // najpierw starszy bajt, potem młodszy
    int mlodszy = Wire.read();
    s[i] = (int16_t)((starszy << 8) | mlodszy);
  }
  return true;
}

void czytajMPU() {
  if (!mpu_ok) return;
  int16_t s[7];
  if (!czytajSurowe(s)) return;
  for (int i = 0; i < 3; i++) {
    akc[i] = s[i] / LSB_NA_G;
    zyro[i] = s[i + 4] / LSB_NA_ST;          // s[3] to temperatura
  }
}

void wypisz() {
  Serial.print("laser_mm:"); Serial.print(laser_mm);
  Serial.print(",ax:"); Serial.print(akc[0], 2);
  Serial.print(",ay:"); Serial.print(akc[1], 2);
  Serial.print(",az:"); Serial.print(akc[2], 2);
  Serial.print(",gx:"); Serial.print(zyro[0], 1);
  Serial.print(",gy:"); Serial.print(zyro[1], 1);
  Serial.print(",gz:"); Serial.print(zyro[2], 1);
  for (int i = 0; i < 4; i++) {
    Serial.print(",M"); Serial.print(i + 1); Serial.print(":");
    Serial.print(moc[i], 0);
  }
  Serial.println();
}

// ================== KOMENDY ==================
bool chce_test = false;
bool chce_wibracje = false;

String linia = "";

void obsluzLinie() {
  char z = linia.charAt(0);
  float liczba = linia.substring(1).toFloat();
  if (z == 'u' || z == 'U') {
    if (millis() - czas_zera < CZAS_STARTU_ESC_MS) {
      Serial.println("Chwila! ESC się uruchamiają. Wpisz u za 3 sekundy.");
      return;
    }
    uzbrojony = true;
    Serial.println("UZBROJONY! Uwaga na śmigła. Wpisz t, żeby zacząć test.");
    pokazStan();
  } else if (z == 't' || z == 'T') {
    if (uzbrojony) {
      for (int i = 0; i < 4; i++) moc_zadana[i] = 0;
      chce_test = true;
    } else {
      Serial.println("Najpierw uzbrój: wpisz u");
    }
  } else if (z == 'm' || z == 'M') {
    // "m 3 30": pierwsza liczba = silnik (0 = wszystkie), druga = moc [%]
    String reszta = linia.substring(1);
    reszta.trim();
    int spacja = reszta.indexOf(' ');
    int nr = reszta.substring(0, spacja).toInt();
    float m = spacja > 0 ? reszta.substring(spacja + 1).toFloat() : -1;
    if (!uzbrojony) {
      Serial.println("Najpierw uzbrój: wpisz u");
    } else if (nr < 0 || nr > 4 || m < 0 || m > MOC_TESTU) {
      Serial.println("Np. m 3 30 (M3 na 30%) albo m 0 30 (wszystkie). Moc 0.." + String(MOC_TESTU, 0));
    } else {
      for (int i = 0; i < 4; i++) {
        if (nr == 0 || nr == i + 1) moc_zadana[i] = m;
      }
      Serial.println(nr == 0 ? "Wszystkie -> " + String(m, 0) + "%"
                             : "M" + String(nr) + " -> " + String(m, 0) + "%");
    }
  } else if (z == 'w' || z == 'W') {
    if (!uzbrojony) {
      Serial.println("Najpierw uzbrój: wpisz u");
    } else if (!mpu_ok) {
      Serial.println("MPU6050 nie działa. Sprawdź kabel i wpisz s (po x).");
    } else {
      for (int i = 0; i < 4; i++) moc_zadana[i] = 0;
      chce_wibracje = true;
    }
  } else if (z == 'd' || z == 'D') {
    int n = (int)liczba;
    if (!mpu_ok) Serial.println("MPU6050 nie działa.");
    else if (n < 0 || n > 6 || linia.length() < 2) Serial.println("Np. d 3 (44 Hz). 0 = bez filtra, 6 = 5 Hz.");
    else {
      dlpf = n;
      zapiszMPU(0x1A, dlpf);
      Serial.println("DLPF = " + String(dlpf));
    }
  } else if (z == 's' || z == 'S') {
    if (!uzbrojony) startCzujnikow();
  } else if (z == 'f' || z == 'F') {
#ifdef TRYB_ESC_RC
    Serial.println("W TRYB_ESC_RC częstotliwość to zawsze 50 Hz.");
#else
    if (uzbrojony) Serial.println("Najpierw x (rozbrój), potem f.");
    else if (liczba < 50 || liczba > 40000) Serial.println("Podaj od 50 do 40000, np. f 1000");
    else {
      pwm_hz = liczba;
      for (int i = 0; i < 4; i++) ledcChangeFrequency(PINY_SILNIKOW[i], pwm_hz, PWM_BITY);
      Serial.println("PWM: " + String(pwm_hz) + " Hz");
    }
#endif
  } else {
    Serial.println("Znam komendy: u, t, w, x, s, m <nr> <moc>, d <0-6>, f <Hz>");
  }
}

void obsluzSerial() {
  while (Serial.available() > 0) {
    char z = Serial.read();
    if (linia.length() == 0 && (z == 'x' || z == 'X' || z == ' ')) {
      stop("komenda x");
      continue;
    }
    if (z == '\n' || z == '\r') {
      if (linia.length() > 0) obsluzLinie();
      linia = "";
    } else {
      linia += z;
    }
  }
}

// Wszystko, co dzieje się „w tle”: komendy, BOOT, czujniki, wypisywanie.
void pilnuj() {
  obsluzSerial();
  if (uzbrojony && digitalRead(PIN_STOP) == LOW) stop("przycisk BOOT");
  if (cichy) return;            // test wibracji: magistrala I2C tylko dla MPU, tabela bez wtrąceń
  czytajLaser();
  if (millis() - czas_wypisu >= CO_ILE_MS) {
    czas_wypisu = millis();
    czytajMPU();
    wypisz();
  }
}

// Ustawia moc jednego silnika (nr 0..3 = M1..M4) albo wszystkich (nr 4).
void ustawGrupe(int nr, float m) {
  for (int i = 0; i < 4; i++) {
    if (nr == 4 || nr == i) wyslijMoc(i, m);
  }
}

// Płynnie zmienia moc silnika nr (0..3, albo 4 = wszystkie) od..do w czasie ms.
// False = był STOP.
bool plynnie(int nr, float od, float do_mocy, unsigned long ms) {
  unsigned long start = millis();
  while (true) {
    pilnuj();
    if (!uzbrojony) return false;
    unsigned long minelo = millis() - start;
    if (minelo >= ms) break;
    ustawGrupe(nr, od + (do_mocy - od) * minelo / ms);
    delay(2);
  }
  ustawGrupe(nr, do_mocy);
  return true;
}

// ================== TEST WIBRACJI ==================
// Przez ms milisekund czyta MPU6050 najszybciej, jak się da, i liczy
// odchylenie standardowe każdej osi (jak bardzo odczyty skaczą).
// Wynik trafia do wib_odch, wib_przester, wib_hz. False = był STOP.
bool zmierzWibracje(unsigned long ms) {
  double suma[6] = {0, 0, 0, 0, 0, 0};
  double suma_kw[6] = {0, 0, 0, 0, 0, 0};
  long n = 0;
  wib_przester = 0;
  unsigned long start = millis();
  while (millis() - start < ms) {
    pilnuj();                                // komendy, x i BOOT działają cały czas
    if (!uzbrojony) return false;
    int16_t s[7];
    if (!czytajSurowe(s)) continue;
    for (int k = 0; k < 6; k++) {
      int16_t v = s[k < 3 ? k : k + 1];      // s[3] to temperatura – pomijamy
      if (v == 32767 || v == -32768) wib_przester++;
      double x = (k < 3) ? v / LSB_NA_G : v / LSB_NA_ST;
      suma[k] += x;
      suma_kw[k] += x * x;
    }
    n++;
  }
  for (int k = 0; k < 6; k++) {
    if (n == 0) { wib_odch[k] = -1; continue; }   // brak odczytów
    double srednia = suma[k] / n;
    double wariancja = suma_kw[k] / n - srednia * srednia;
    wib_odch[k] = sqrt(wariancja > 0 ? wariancja : 0);
  }
  wib_hz = n * 1000 / ms;
  return true;
}

void wypiszWiersz(String nazwa) {
  Serial.print(nazwa);
  Serial.print("\t");
  for (int k = 0; k < 6; k++) {
    Serial.print(wib_odch[k], k < 3 ? 2 : 1);
    Serial.print("\t");
  }
  Serial.print(wib_przester);
  Serial.print("\t");
  Serial.print(wib_hz);
  Serial.print("\t");
  float najgorsze = max(wib_odch[0], max(wib_odch[1], wib_odch[2]));
  if (wib_hz == 0) Serial.println("BRAK DANYCH z MPU6050");
  else if (wib_przester > 0 || najgorsze > AKC_ZLE_G) Serial.println("ŹLE");
  else if (najgorsze > AKC_DOBRZE_G) Serial.println("UWAGA");
  else Serial.println("OK");
}

// Spokój, potem M1..M4 i wszystkie razem, każdy na mocach z POZIOMY_WIBRACJI.
bool testWibracjiKroki() {
  Serial.println();
  Serial.println("TEST WIBRACJI. Odchylenie standardowe: akc w g, żyro w °/s. DLPF = " + String(dlpf));
  Serial.println("krok\takcX\takcY\takcZ\tżyroX\tżyroY\tżyroZ\tprzester\tHz\tocena");
  if (!plynnie(4, 0, 0, CZAS_USTALANIA_MS)) return false;
  if (!zmierzWibracje(CZAS_POMIARU_WIBRACJI_MS)) return false;
  wypiszWiersz("spokój");
  for (int nr = 0; nr <= 4; nr++) {          // 0..3 = M1..M4, 4 = wszystkie razem
    float poprzednia = 0;
    for (int p = 0; p < ILE_POZIOMOW; p++) {
      float m = min((float)POZIOMY_WIBRACJI[p], MOC_TESTU);
      if (!plynnie(nr, poprzednia, m, 1000)) return false;          // płynnie do nowej mocy
      if (!plynnie(nr, m, m, CZAS_USTALANIA_MS)) return false;     // obroty się ustalają
      if (!zmierzWibracje(CZAS_POMIARU_WIBRACJI_MS)) return false;
      String kto = "razem";
      if (nr < 4) kto = "M" + String(nr + 1);
      wypiszWiersz(kto + " " + String(m, 0) + "%");
      poprzednia = m;
    }
    if (!plynnie(nr, poprzednia, 0, 1000)) return false;
    if (!plynnie(nr, 0, 0, PRZERWA_MS)) return false;
  }
  return true;
}

void testWibracji() {
  cichy = true;
  bool caly = testWibracjiKroki();
  cichy = false;
  ustawGrupe(4, 0);
  for (int i = 0; i < 4; i++) moc_zadana[i] = 0;   // komenda m wpisana w trakcie testu nie rusza silników
  if (caly) Serial.println("Koniec testu wibracji. Porównaj wiersze z wierszem „spokój”.");
  else Serial.println("Test wibracji przerwany.");
}

void testSilnikow() {
  Serial.println("TEST SILNIKÓW po kolei (0 -> " + String(MOC_TESTU, 0) + "% -> 0).");
  for (int i = 0; i < 4; i++) {
    Serial.println("M" + String(i + 1) + " ...");
    if (!plynnie(i, 0, MOC_TESTU, CZAS_W_GORE_MS)) return;
    if (!plynnie(i, MOC_TESTU, MOC_TESTU, CZAS_NA_GORZE_MS)) return;
    if (!plynnie(i, MOC_TESTU, 0, CZAS_W_DOL_MS)) return;
    if (i < 3 && !plynnie(i, 0, 0, PRZERWA_MS)) return;
  }
  Serial.println("Test skończony. Wpisz t, żeby powtórzyć, albo x.");
}

// Komenda m: moc płynnie dąży do moc_zadana (najwyżej RAMPA_M % na sekundę).
void rampaM() {
  float dt = (millis() - czas_rampy) / 1000.0;
  czas_rampy = millis();
  if (!uzbrojony) return;
  float krok = RAMPA_M * dt;
  for (int i = 0; i < 4; i++) {
    float m = moc[i];
    if (m < moc_zadana[i]) m = min(m + krok, moc_zadana[i]);
    else m = max(m - krok, moc_zadana[i]);
    if (m != moc[i]) wyslijMoc(i, m);
  }
}

void setup() {
  silnikiNaZero();           // NAJPIERW silniki na 0!
  silnikiStart();            // od razu impulsy „stop” – ESC się uzbrajają
  Serial.begin(115200);
  delay(1000);
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000);     // kabel I2C ok. 1 m
  Wire.setTimeOut(50);
  Serial.println("TEST DRONA");
  startCzujnikow();
  Serial.println("Komendy: u = uzbrój, t = test silników, w = test wibracji, m 3 30 = M3 na 30%, m 0 30 = wszystkie, d 3 = filtr MPU, x = STOP, s = skan I2C, f 1000 = PWM 1000 Hz.");
#ifndef TRYB_ESC_RC
  Serial.println("PWM: " + String(pwm_hz) + " Hz");
#endif
}

void loop() {
  pilnuj();
  if (chce_test) {
    chce_test = false;
    for (int i = 0; i < 4; i++) wyslijMoc(i, 0);   // wyłącz to, co ustawiła komenda m
    testSilnikow();
    for (int i = 0; i < 4; i++) wyslijMoc(i, 0);
    czas_rampy = millis();
  }
  if (chce_wibracje) {
    chce_wibracje = false;
    ustawGrupe(4, 0);                        // wyłącz to, co ustawiła komenda m
    testWibracji();
    czas_rampy = millis();
  }
  rampaM();
}
