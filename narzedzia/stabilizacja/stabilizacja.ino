/*
 * ==============================================================
 *  STABILIZACJA – narzędzie dla prowadzącego (wersja próbna)
 *  Kurs „Inżynieria dronowa” – Uniwersytet Dzieci
 * ==============================================================
 *
 *  PEŁNA ŚCIEŻKA URUCHAMIANIA I SZUKANIA BŁĘDÓW (etap po etapie,
 *  z tym, co ma wyjść, i co zrobić, gdy nie wychodzi):
 *  URUCHAMIANIE.md w tym folderze.
 *
 *  CO ROBI
 *   Trzyma drona POZIOMO na pałąku. Gdy dron się przechyla, ciąg
 *   idzie w bok, dron dociska się do pałąka i nie leci w górę.
 *   Regulator PID na kątach z MPU6050 dodaje mocy silnikom po
 *   opadającej stronie i ujmuje po podniesionej. Gaz (moc wspólną
 *   dla wszystkich silników) zadajesz ręcznie komendą g.
 *   Dodatkowo hamuje obrót drona wokół pałąka (odchylenie, „yaw”).
 *
 *  ZNAKI (widok z góry, przód u góry)
 *   przechyl   [°]   + = prawa strona w dół
 *   pochylenie [°]   + = nos w górę
 *   obrot      [°/s] + = obrót w prawo (zgodnie z zegarem)
 *
 *  SILNIKI (jak w js/config.js)
 *   M1 przód-lewy CW    M2 przód-prawy CCW
 *   M4 tył-lewy  CCW    M3 tył-prawy   CW
 *
 *  ZANIM ZAŁOŻYSZ ŚMIGŁA – OBOWIĄZKOWO
 *   0. Kolejność i kierunki silników: u, potem t (w tym szkicu).
 *      Silniki ruszają po kolei na 15%: M1 przód-lewy, M2 przód-prawy,
 *      M3 tył-prawy, M4 tył-lewy. Sprawdź, czy kręci się ten z napisem
 *      i w dobrą stronę (M1, M3 zgodnie z zegarem; M2, M4 przeciwnie,
 *      patrząc z góry). Wibracje: narzedzia/test_drona, komenda w.
 *   1. Mocowanie czujnika: wpisz o i rób, co każe program
 *      (dron płasko, potem podnieś stronę M1–M2). Program sam ustawi
 *      osie i wypisze 3 linie – wklej je do KONFIGURACJI na stałe.
 *      PRZÓD = strona M1 i M2, PRAWA = strona M2 i M3 (wg napisów
 *      na ramie, NIE wg tego, z której strony stoisz).
 *      Sprawdź na Serial Plotterze:
 *        podnieś stronę M1–M2        -> pochylenie rośnie (+)
 *        opuść stronę M2–M3          -> przechyl rośnie (+)
 *        obróć w prawo (z góry)      -> obrot dodatni
 *   2. BEZ ŚMIGIEŁ: połóż drona płasko, u (kalibracja ok. 2 s), g 25.
 *        opuść stronę M2–M3 ręką     -> M2 i M3 rosną, M1 i M4 maleją
 *        podnieś stronę M1–M2        -> M3 i M4 rosną, M1 i M2 maleją
 *        obróć w prawo (z góry)      -> M1 i M3 rosną, M2 i M4 maleją
 *      Odwrotnie? NIE zakładaj śmigieł – coś jest źle podłączone
 *      albo źle ustawione. Regulator z odwrotnym znakiem przewróci drona.
 *
 *  LOT NA PAŁĄKU
 *   u (dron płasko i nieruchomo) -> g 30 -> g 40 -> g 50 ... małymi
 *   krokami, aż dron się uniesie. Na Plotterze patrz na przechyl
 *   i pochylenie – mają być blisko 0.
 *   Kalibracja jest tylko przy pierwszym u. Po STOP (x, KAT_MAX, BOOT)
 *   wpisz znowu u – uzbraja od razu (po 1 s), bez kalibracji.
 *   Dron stoi płasko, a kąty „odjechały” od 0? x, potem k (kalibracja od nowa).
 *
 *  AUTOSTROJENIE (komenda a) – zamiast strojenia ręcznego
 *   Dron musi WISIEĆ na pałąku: u, g 60 (albo tyle, ile trzeba, żeby się
 *   uniósł), poczekaj, aż gaz dojdzie, potem a. Program huśta drona
 *   najpierw na boki, potem przód–tył (ok. 10–20 s na oś), mierzy wahania
 *   i sam ustawia Kp, Ki, Kd. Na koniec wypisuje 3 linie do KONFIGURACJI.
 *   Stałe ciągnięcie (kabel) uwzględnia sam – całka startuje z poprawką.
 *   a 8 = mocniejsze huśtanie (domyślnie 5%). „Dron się nie huśta” ->
 *   mocniej; wahania > 20° -> słabiej. x przerywa w każdej chwili.
 *   Wynik to ostrożny punkt startowy – potem można go dostroić ręcznie.
 *
 *  STROJENIE RĘCZNE (zmieniasz na żywo, bez wgrywania)
 *   Rząd wielkości: Kp 0.1–0.3, Kd ok. 1/5 Kp, Ki 0.1–0.3.
 *   1. Ki = 0. Zwiększaj Kp razem z Kd (p 0.2 d 0.04, p 0.25 d 0.05 ...),
 *      aż dron zacznie się kołysać. Wtedy cofnij o krok.
 *   2. Kołysze się? Spróbuj trochę więcej Kd (d 0.06) – wytłumia.
 *      Za duże Kd = silniki „trzeszczą” i nerwowo skaczą.
 *   3. Dron stale trochę przechylony (kabel, słabszy silnik)?
 *      Dodaj Ki (i 0.1 ... 0.3). Za dużo = wolne, szerokie bujanie.
 *   4. Dron kręci się wokół pałąka? Zwiększ Kp_yaw (y 0.1).
 *
 *  BEZPIECZEŃSTWO
 *   - Start ROZBROJONY (czerwona). u = uzbrojenie (zielona), pierwsze u
 *     najpierw kalibruje.
 *   - x albo spacja = STOP. Przycisk BOOT = STOP.
 *   - STOP sam: przechył > KAT_MAX (45°), brak odczytu z MPU > 50 ms.
 *     Limitu czasu lotu nie ma (CZAS_MAX_MS = 0); można go włączyć.
 *   - Moc nigdy ponad MAX_MOC. Gaz zmienia się rampą.
 *
 *  KOMENDY (Serial Monitor, 115200, „Nowa linia”)
 *   u – uzbrój (pierwsze u z kalibracją)      x – STOP
 *   k – kalibracja od nowa (tylko gdy rozbrojony, dron płasko)
 *   g 50 – gaz 50% (samo 50 też działa)
 *   p 0.4 – Kp    i 0.05 – Ki    d 0.06 – Kd    y 0.05 – Kp_yaw
 *   a – autostrojenie PID (dron wisi na pałąku), a 8 – mocniejsze huśtanie
 *   t – test kolejności i kierunków silników (po u, przy gazie 0)
 *   n – wypisz nastawy
 *   o – wykryj mocowanie czujnika (tylko gdy rozbrojony); potem wykres
 *       jest wyłączony, żeby wynik nie uciekł z ekranu
 *   w – włącz / wyłącz cały wykres (linie dla Serial Plottera)
 *   w 1 .. w 5 – włącz / wyłącz jedną linię wykresu:
 *       1 przechyl, 2 pochylenie, 3 obrot, 4 gaz, 5 silniki M1–M4
 *   r – raport tekstem co 0.1 s (zamiast wykresu): kąty wg drona
 *       (na boki, przód–tył), ile poprawki daje całka, szum żyroskopu
 *       i liczniki błędów I2C (opis niżej: SZUKANIE PROBLEMÓW)
 *   f 20 – filtr członu D w Hz (f 0 = bez filtra, jak w starej wersji)
 *   e 100 – częstotliwość impulsów ESC: 50–400 Hz (tylko gdy rozbrojony)
 *
 *  OGRANICZENIE
 *   ESC dostają nowy impuls 50 razy na sekundę (ESC_HZ, tak każe
 *   dokumentacja). Regulator liczy 200 razy na sekundę, ale silniki
 *   dowiadują się o poprawce nawet po 20 ms. Dlatego nastawy muszą być
 *   spokojne i szybko pojawiają się oscylacje. Spróbuj e 100, potem
 *   e 200 (impuls 1–2 ms nadal się mieści) – najpierw BEZ ŚMIGIEŁ:
 *   u, t, g 30 – czy wszystkie silniki ruszają i kręcą się równo.
 *   Działa? Wpisz tę wartość do ESC_HZ na stałe. Dziwnie? e 50.
 *   Porównanie: autostrojenie (a) przy 50 i przy 200 Hz – im krótszy
 *   okres wahań, tym szybciej dron reaguje i tym mocniejsze mogą być nastawy.
 *
 *  SZUKANIE PROBLEMÓW (komenda r, dron wisi na pałąku)
 *   szum żyro – drgania, które widzi czujnik. Porównaj: silniki stoją
 *     (zwykle ułamek °/s) i dron wisi. Kilka razy więcej w locie =
 *     drgania ramy: wytłum mocowanie MPU (pianka), sprawdź śmigła
 *     (pęknięte, krzywe, niewyważone) i luźne silniki. Duży szum
 *     zmusza do małego Kd, a bez Kd nie da się dać większego Kp.
 *   I2C błędy / skoki rosną, gdy kręcą się silniki – zakłócenia na
 *     kablu do czujnika. Skręć SDA i SCL każdy z przewodem GND,
 *     odsuń od przewodów silników, skróć kabel. Program wyrzuca złe
 *     odczyty, ale przy wielu z nich regulator „widzi” gorzej.
 *   resety > 0 – MPU6050 traci ustawienia przy pracy silników, czyli
 *     siada mu zasilanie: kondensator 10 µF + 100 nF przy czujniku,
 *     osobne, czyste 3,3 V. Program sam go ustawia od nowa.
 *   kąty ~0°, a dron wizualnie krzywo – kalibracja (x, k na poziomie).
 *   całka stoi na max – kabel ciągnie za mocno, popraw jego prowadzenie.
 *
 *  PODŁĄCZENIE: I2C SDA 6, SCL 7 (MPU6050), ESC M1..M4: 18, 19, 20, 21.
 *  Tylko regulatory RC (impuls 1000–2000 us). Kondensator low-ESR na ESC!
 */

#include <Wire.h>

// ================== KONFIGURACJA ==================
const int PIN_SDA = 6;
const int PIN_SCL = 7;
const int PINY_SILNIKOW[4] = {18, 19, 20, 21};   // M1, M2, M3, M4
const int PIN_STOP = 9;          // przycisk BOOT = STOP awaryjny

const float MAX_MOC = 90;        // [%] Lekcje mają 40%, ale dron unosi się dopiero
                                 // przy 60–80%, a regulator potrzebuje zapasu w górę.
const float RAMPA_GAZU = 25;     // [% na sekundę] jak szybko zmienia się gaz
const float PROG_PID = 15;       // [%] poniżej tego gazu regulator jest wyłączony
const float KOREKTA_MAX = 20;    // [%] największa poprawka przechyłu/pochylenia
const float KOREKTA_CALKI = 15;  // [%] największa część poprawki od Ki (anti-windup);
                                 // musi wystarczyć na stałe ciągnięcie (kabel)
const float KOREKTA_YAW_MAX = 10;// [%] największa poprawka obrotu
const float KAT_MAX = 45;        // [°] większy przechył = STOP
const unsigned long CZAS_MAX_MS = 0;       // najdłuższy lot [ms]; 0 = bez limitu

// Nastawy startowe. Zmieniasz je komendami p, i, d, y.
// Sprawdzone na naszym dronie na pałąku (20.11, gaz ok. 45%, ESC 50 Hz):
// p 0.3 + d 0.06 już mocno oscylowało, p 0.2 + d 0.04 trzymało za słabo.
float Kp = 0.25;                 // [% na stopień]
float Ki = 0.2;                  // [% na stopień·sekundę] – wyrównuje kabel / słabszy silnik
float Kd = 0.05;                 // [% na °/s]
float Kp_yaw = 0.0;              // [% na °/s] – y 0.05, gdy dron kręci się wokół pałąka

// Mocowanie MPU6050: która oś czujnika patrzy do PRZODU drona (strona
// M1–M2), która w LEWO (strona M1–M4), a która do GÓRY.
// 1 = X, 2 = Y, 3 = Z, minus = w przeciwną stronę.
// Płytka GY-521 elementami do góry, strzałka X do przodu: 1, 2, 3.
// Najprościej: komenda o – program sam wykryje i wypisze te 3 linie.
// Nasz dron (wykryte komendą o, 20.11): X czujnika w lewo, Y do tyłu, Z w górę.
int OS_PRZOD = -2;
int OS_LEWO = 1;
int OS_GORA = 3;

const int DLPF = 3;              // filtr MPU6050: 3 = 44 Hz (tłumi wibracje)
const float FILTR_D_HZ = 20;     // [Hz] filtr prędkości dla członu D (f 0 = bez filtra).
                                 // ESC i tak nie przeniosą szybszych zmian, a szum ramy
                                 // przez D szarpałby silnikami.
const float SKOK_ZYRO = 300;     // [°/s] większy skok między odczytami = przekłamany odczyt I2C
const float AKC_MIN_G = 0.2;     // [g] akcelerometr poza tym zakresem = przekłamany odczyt
const float AKC_MAX_G = 7;
const float ALFA = 0.99;         // filtr komplementarny: ile ufamy żyroskopowi
const unsigned long OKRES_US = 5000;       // regulator 200 razy na sekundę
const int CO_ILE_WYPIS_MS = 50;  // jak często wypisywać na Plotter
const int CO_ILE_TEKST_MS = 100; // jak często raport kątów tekstem (komenda r)

const int ESC_HZ = 50;           // impulsy na sekundę (dokumentacja ESC: 50 Hz)
const int ESC_BITY = 14;
const int IMPULS_ZERO_US = 1000; // impuls „stop” (0%)
const int IMPULS_MAX_US = 2000;  // impuls „pełny gaz” (100%)
const unsigned long CZAS_STARTU_ESC_MS = 3000;  // tyle ESC dostają „stop” po włączeniu, zanim wolno uzbroić
const unsigned long CZAS_PO_STOP_MS = 1000;     // po STOP wystarczy, że silniki staną
const float RUCH_ST = 3;         // [°/s] większe drgania żyro przy kalibracji = „dron się ruszał”
const float MOC_TESTU_T = 15;    // [%] moc w teście kolejności silników (komenda t)

// AUTOSTROJENIE (komenda a): test „huśtania” + reguła Zieglera–Nicholsa
const float AT_H = 5;            // [%] domyślna siła huśtania (a 8 = 8%)
const float AT_HIST = 1.0;       // [°] histereza przełączania – odporność na drgania
const float AT_KAT_MAX = 20;     // [°] większe wahania = przerwij autostrojenie
const float AT_BIAS_KI = 0.3;    // [% na °·s] jak szybko szukamy stałej poprawki (kabel)
const int AT_CYKLE_ROZBIEG = 3;  // tyle pierwszych wahnięć pomijamy (dron się rozkołysuje)
const int AT_CYKLE_POMIAR = 5;   // z tylu wahnięć liczymy wynik
const unsigned long AT_CZEKAJ_MS = 5000;  // tak długo bez przełączenia = „dron się nie huśta”
// Reguła ZN „bez przeregulowania” (ostrożna): Kp = 0.2·Ku, Ki = 0.4·Ku/Tu, Kd = 0.066·Ku·Tu.
// Klasyczna, ostrzejsza ZN: 0.6, 1.2, 0.075.
const float AT_KP = 0.2;
const float AT_KI = 0.4;
const float AT_KD = 0.066;
// ==================================================

const int ADRES_MPU = 0x68;
const float LSB_NA_G = 4096.0;   // zakres ±8 g (wibracje nie przesterują czujnika)
const float LSB_NA_ST = 65.5;    // zakres ±500 °/s

// Stan drona
float przechyl = 0, pochylenie = 0;        // [°] względem poziomu z kalibracji
float v_przechyl = 0, v_pochyl = 0;        // [°/s] jak szybko się przechyla / pochyla
float obrot = 0;                           // [°/s] obrót wokół pałąka
float przechyl_filtr = 0, pochyl_filtr = 0;// [°] wynik filtra komplementarnego
float przechyl0 = 0, pochylenie0 = 0;      // [°] poziom zapamiętany przy kalibracji
float bias[3] = {0, 0, 0};                 // [°/s] zero żyroskopu (osie czujnika)
float vd_przechyl = 0, vd_pochyl = 0;      // [°/s] prędkości po filtrze – do członu D
float filtr_d_hz = FILTR_D_HZ;             // zmieniasz komendą f
float g_poprz[3] = {0, 0, 0};              // poprzedni odczyt żyroskopu (wykrywanie skoków)

// Diagnostyka (komenda r)
unsigned long bledy_i2c = 0;     // odczyt z MPU się nie udał
unsigned long skoki = 0;         // odczyt się udał, ale liczby były bez sensu (zakłócenia)
unsigned long resety_mpu = 0;    // MPU stracił ustawienia (zasilanie / zakłócenia)
float szum_suma = 0;             // do liczenia szumu żyroskopu
unsigned long szum_ile = 0;
unsigned long czas_sprawdzenia = 0;

// ESC
int esc_hz = ESC_HZ;             // zmieniasz komendą e
uint32_t esc_wyslane[4] = {UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX};  // ostatnio wysłane wypełnienie

// Regulator i silniki
bool uzbrojony = false;
bool skalibrowany = false;       // true = mamy zero żyroskopu i poziom – kolejne u bez kalibracji
bool po_stopie = false;          // true = był już STOP (krótsze czekanie przed u)
float gaz = 0, gaz_zadany = 0;             // [%]
float calka_r = 0, calka_p = 0;            // suma błędów przechyłu i pochylenia
float moc[4] = {0, 0, 0, 0};               // [%] wysłane na M1..M4
unsigned long czas_petli = 0, czas_imu = 0, czas_wypisu = 0;
unsigned long czas_zera = 0, czas_uzbrojenia = 0;
bool wykres = true;              // false = nie wypisujemy linii dla Plottera (komenda w)
bool tekst = false;              // true = co 0.1 s czytelna linia z kątami zamiast wykresu (komenda r)
// Które linie pokazać na wykresie (komenda w 1 .. w 5). Obrót domyślnie wyłączony –
// ma duże wartości i spłaszcza resztę wykresu.
bool pokaz[5] = {true, true, false, true, true};
const char *NAZWY_WYKRESU[5] = {"przechyl", "pochylenie", "obrot", "gaz", "silniki M1-M4"};

// Autostrojenie (komenda a)
int at_os = -1;                  // -1 = wyłączone, 0 = przechyl (na boki), 1 = pochylenie (przód–tył)
const char *NAZWY_OSI[2] = {"przechyl (na boki)", "pochylenie (przód-tył)"};
float at_h = AT_H;               // [%] siła huśtania
float at_bias = 0;               // [%] stała poprawka w trakcie testu (np. na ciągnący kabel)
int at_znak = 1;                 // +1 / -1: w którą stronę teraz pchamy
int at_cykl = 0;                 // ile razy przełączyliśmy na +
unsigned long at_t_cyklu = 0, at_t_przel = 0;   // [ms] początek wahnięcia, ostatnie przełączenie
float at_min = 0, at_max = 0;    // [°] najmniejszy / największy kąt w wahnięciu
float at_suma_a = 0, at_suma_t = 0;          // suma wahań [°] i okresów [s]
float at_Kp[2], at_Ki[2], at_Kd[2], at_bias_os[2];   // wynik dla każdej osi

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
  m = constrain(m, 0, MAX_MOC);
  moc[nr] = m;
  float impuls_us = IMPULS_ZERO_US + m / 100.0 * (IMPULS_MAX_US - IMPULS_ZERO_US);
  uint32_t wypelnienie = impuls_us * esc_hz * (1 << ESC_BITY) / 1000000.0;
  // Wysyłamy tylko zmianę – ciągłe nadpisywanie potrafi zaburzyć impulsy.
  if (wypelnienie == esc_wyslane[nr]) return;
  esc_wyslane[nr] = wypelnienie;
  ledcWrite(PINY_SILNIKOW[nr], wypelnienie);
}

void silnikiStart() {
  for (int i = 0; i < 4; i++) {
    ledcAttach(PINY_SILNIKOW[i], esc_hz, ESC_BITY);
    wyslijMoc(i, 0);
  }
  pinMode(PIN_STOP, INPUT_PULLUP);
  czas_zera = millis();
  pokazStan();
}

// Komenda e: inna częstotliwość impulsów ESC (tylko rozbrojony).
void ustawEscHz(int hz) {
  // Najpierw bez impulsów: po zmianie częstotliwości stare wypełnienie dałoby zły
  // impuls (np. 4 ms przy przejściu 200 -> 50 Hz), a ESC mógłby wziąć go za pełny gaz.
  for (int i = 0; i < 4; i++) {
    ledcWrite(PINY_SILNIKOW[i], 0);
    esc_wyslane[i] = 0;
  }
  delay(25);                     // dłużej niż jeden okres przy 50 Hz
  bool ok = true;
  for (int i = 0; i < 4; i++) {
    if (ledcChangeFrequency(PINY_SILNIKOW[i], hz, ESC_BITY) == 0) ok = false;
  }
  if (ok) {
    esc_hz = hz;
  } else {
    for (int i = 0; i < 4; i++) ledcChangeFrequency(PINY_SILNIKOW[i], esc_hz, ESC_BITY);
    Serial.println("Nie udało się zmienić częstotliwości - zostaje " + String(esc_hz) + " Hz.");
  }
  for (int i = 0; i < 4; i++) {
    esc_wyslane[i] = UINT32_MAX;
    wyslijMoc(i, 0);             // impuls „stop” w nowej częstotliwości
  }
  czas_zera = millis();          // ESC dostały chwilę bez sygnału – niech się ustabilizują
  po_stopie = false;             // jak po włączeniu: 3 s przed u
  if (ok) Serial.println("ESC: " + String(esc_hz) + " Hz. Najpierw BEZ ŚMIGIEŁ: u, t, g 30 - czy silniki kręcą się równo.");
}

void stop(String powod) {
  uzbrojony = false;
  gaz = 0;
  gaz_zadany = 0;
  calka_r = 0;
  calka_p = 0;
  for (int i = 0; i < 4; i++) wyslijMoc(i, 0);
  czas_zera = millis();
  po_stopie = true;
  at_os = -1;                    // przerywa autostrojenie
  String dalej = ". Dalej: u";
  if (skalibrowany) dalej += " (bez kalibracji)";
  Serial.println("STOP! Powód: " + powod + dalej + ".");
  pokazStan();
}

// ================== MPU6050 ==================
void zapiszMPU(byte rejestr, byte wartosc) {
  Wire.beginTransmission(ADRES_MPU);
  Wire.write(rejestr);
  Wire.write(wartosc);
  Wire.endTransmission();
}

bool mpuStart() {
  Wire.beginTransmission(ADRES_MPU);
  if (Wire.endTransmission() != 0) return false;
  zapiszMPU(0x6B, 0x01);   // obudź, zegar z żyroskopu (stabilniejszy)
  zapiszMPU(0x19, 0x00);   // bez dzielnika próbkowania
  zapiszMPU(0x1A, DLPF);   // filtr dolnoprzepustowy
  zapiszMPU(0x1B, 0x08);   // żyroskop ±500 °/s
  zapiszMPU(0x1C, 0x10);   // akcelerometr ±8 g
  return true;
}

// Czyta 14 bajtów od rejestru 0x3B: akc X,Y,Z, temperatura, żyro X,Y,Z.
bool czytajSurowe(int16_t s[7]) {
  Wire.beginTransmission(ADRES_MPU);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(ADRES_MPU, 14) != 14) return false;
  for (int i = 0; i < 7; i++) {
    int starszy = Wire.read();     // najpierw starszy bajt, potem młodszy
    int mlodszy = Wire.read();
    s[i] = (int16_t)((starszy << 8) | mlodszy);
  }
  return true;
}

// Jeden rejestr MPU6050. -1 = nie udało się odczytać.
int czytajRejestr(byte rejestr) {
  Wire.beginTransmission(ADRES_MPU);
  Wire.write(rejestr);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(ADRES_MPU, 1) != 1) return -1;
  return Wire.read();
}

// Czy MPU6050 ma nadal nasze ustawienia? Błąd odczytu liczymy jako „tak”.
bool mpuUstawieniaOk() {
  int zegar = czytajRejestr(0x6B), filtr = czytajRejestr(0x1A);
  int zyro = czytajRejestr(0x1B), akc = czytajRejestr(0x1C);
  if (zegar < 0 || filtr < 0 || zyro < 0 || akc < 0) return true;
  return (zegar & 0x47) == 0x01 && (filtr & 0x07) == DLPF && (zyro & 0x18) == 0x08 && (akc & 0x18) == 0x10;
}

// Co 0,5 s. Spadek napięcia albo zakłócenia od silników potrafią zresetować MPU6050:
// wtedy zasypia albo wraca do zakresów ±2 g / ±250 °/s i regulator dostaje złe liczby.
void sprawdzMPU() {
  if (millis() - czas_sprawdzenia < 500) return;
  czas_sprawdzenia = millis();
  if (mpuUstawieniaOk() || mpuUstawieniaOk()) return;   // dwa razy – jeden zły odczyt to jeszcze nie reset
  resety_mpu++;
  Serial.println("Uwaga! MPU6050 stracił ustawienia (zasilanie albo zakłócenia) - ustawiam od nowa.");
  mpuStart();
}

// Wybiera oś czujnika według numeru 1..3 (minus = w przeciwną stronę).
float osCzujnika(const float v[3], int nr) {
  return nr > 0 ? v[nr - 1] : -v[-nr - 1];
}

// Wektor osi czujnika dla numeru 1..3 (minus = w przeciwną stronę).
void wektorOsi(int nr, int w[3]) {
  w[0] = 0;
  w[1] = 0;
  w[2] = 0;
  int k = abs(nr) - 1;
  if (k >= 0 && k <= 2) w[k] = nr > 0 ? 1 : -1;
}

// Czy OS_PRZOD, OS_LEWO, OS_GORA mają sens? Przód × lewo musi dać górę.
// Inaczej żyroskop miałby odwrotne znaki i regulator przewróciłby drona.
bool mocowanieOk() {
  int f[3], l[3], g[3];
  wektorOsi(OS_PRZOD, f);
  wektorOsi(OS_LEWO, l);
  wektorOsi(OS_GORA, g);
  int c0 = f[1] * l[2] - f[2] * l[1];
  int c1 = f[2] * l[0] - f[0] * l[2];
  int c2 = f[0] * l[1] - f[1] * l[0];
  return (c0 != 0 || c1 != 0 || c2 != 0) && c0 == g[0] && c1 == g[1] && c2 == g[2];
}

// Średnie przyspieszenie z ok. 0,5 s, w osiach czujnika [g].
bool sredniaAkc(float a[3]) {
  double suma[3] = {0, 0, 0};
  int ile = 0;
  for (int n = 0; n < 200; n++) {
    int16_t s[7];
    if (czytajSurowe(s)) {
      for (int k = 0; k < 3; k++) suma[k] += s[k] / LSB_NA_G;
      ile++;
    }
    delay(2);
  }
  if (ile < 100) return false;
  for (int k = 0; k < 3; k++) a[k] = suma[k] / ile;
  return true;
}

// Numer osi (1..3, minus = ujemna) o największej wartości.
int najwiekszaOs(const float a[3]) {
  int k = 0;
  for (int i = 1; i < 3; i++) {
    if (fabs(a[i]) > fabs(a[k])) k = i;
  }
  return a[k] >= 0 ? k + 1 : -(k + 1);
}

void odliczaj(int sekundy) {
  for (int i = sekundy; i > 0; i--) {
    Serial.println("  " + String(i) + "...");
    delay(1000);
  }
}

// Komenda o: wykrywa mocowanie czujnika z dwóch pomiarów grawitacji.
// 1) dron płasko – oś, która widzi +1 g, patrzy do GÓRY,
// 2) podniesiony przód (M1–M2) – oś, która zyskała grawitację, patrzy do PRZODU.
// LEWO wynika z dwóch pierwszych (góra × przód).
void wykryjOrientacje() {
  float a[3], b[3];
  Serial.println("ORIENTACJA 1/2: połóż drona PŁASKO i nie ruszaj.");
  odliczaj(3);
  if (!sredniaAkc(a)) {
    Serial.println("Brak odczytów z MPU6050.");
    return;
  }
  int gora = najwiekszaOs(a);
  if (fabs(a[abs(gora) - 1]) < 0.8) {
    Serial.println("Dron nie leży płasko albo czujnik źle działa. Spróbuj jeszcze raz (o).");
    return;
  }
  Serial.println("ORIENTACJA 2/2: podnieś PRZÓD drona – stronę M1 i M2 – o ok. 30–45° i trzymaj.");
  odliczaj(5);
  if (!sredniaAkc(b)) {
    Serial.println("Brak odczytów z MPU6050.");
    return;
  }
  b[abs(gora) - 1] = 0;          // patrzymy tylko na dwie poziome osie
  int przod = najwiekszaOs(b);
  if (fabs(b[abs(przod) - 1]) < 0.3) {
    Serial.println("Przód był za mało podniesiony. Spróbuj jeszcze raz (o) i podnieś wyżej.");
    return;
  }
  int f[3], u[3];
  wektorOsi(przod, f);
  wektorOsi(gora, u);
  int l[3] = {u[1] * f[2] - u[2] * f[1], u[2] * f[0] - u[0] * f[2], u[0] * f[1] - u[1] * f[0]};
  int lewo = 0;
  for (int k = 0; k < 3; k++) {
    if (l[k] != 0) lewo = l[k] * (k + 1);
  }
  OS_PRZOD = przod;
  OS_LEWO = lewo;
  OS_GORA = gora;
  if (!mocowanieOk()) {          // nie powinno się zdarzyć – na wszelki wypadek
    Serial.println("Coś poszło nie tak. Spróbuj jeszcze raz (o).");
    OS_PRZOD = 1;
    OS_LEWO = 2;
    OS_GORA = 3;
    return;
  }
  przechyl_filtr = 0;            // filtr startuje od nowa z nowymi osiami
  pochyl_filtr = 0;
  skalibrowany = false;          // poziom był liczony w starych osiach – u skalibruje od nowa
  Serial.println("Gotowe – działa od razu. Żeby zostało po resecie, wklej do KONFIGURACJI:");
  Serial.println("int OS_PRZOD = " + String(OS_PRZOD) + ";");
  Serial.println("int OS_LEWO = " + String(OS_LEWO) + ";");
  Serial.println("int OS_GORA = " + String(OS_GORA) + ";");
  Serial.println("Teraz sprawdź znaki na Plotterze (opis w punkcie 1 na górze szkicu).");
}

// Czyta czujnik i liczy kąty. False = nie udało się odczytać.
bool czytajIMU(float dt) {
  int16_t s[7];
  if (!czytajSurowe(s)) {
    bledy_i2c++;
    return false;
  }
  float a[3], g[3];
  for (int k = 0; k < 3; k++) {
    a[k] = s[k] / LSB_NA_G;
    g[k] = s[k + 4] / LSB_NA_ST - bias[k];   // s[3] to temperatura
  }
  // Zakłócenia od silników potrafią przekłamać bity na długim kablu I2C. Taki odczyt
  // (nagły skok żyroskopu albo akcelerometr bez sensu) wyrzucamy, zamiast szarpnąć silnikami.
  float a_dl = sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
  bool skok = a_dl < AKC_MIN_G || a_dl > AKC_MAX_G;
  for (int k = 0; k < 3; k++) {
    if (fabs(g[k] - g_poprz[k]) > SKOK_ZYRO) skok = true;
    g_poprz[k] = g[k];           // zawsze – prawdziwa zmiana przejdzie już w następnym odczycie
  }
  if (skok) {
    skoki++;
    return false;
  }
  float a_przod = osCzujnika(a, OS_PRZOD), a_lewo = osCzujnika(a, OS_LEWO), a_gora = osCzujnika(a, OS_GORA);
  float g_przod = osCzujnika(g, OS_PRZOD), g_lewo = osCzujnika(g, OS_LEWO), g_gora = osCzujnika(g, OS_GORA);

  // Szum żyroskopu: różnica między kolejnymi odczytami (prawdziwy ruch drona jest wolny).
  float d_r = g_przod - v_przechyl, d_p = -g_lewo - v_pochyl;
  szum_suma += d_r * d_r + d_p * d_p;
  szum_ile += 2;

  v_przechyl = g_przod;     // obrót wokół osi „przód”: prawa strona w dół = +
  v_pochyl = -g_lewo;       // obrót wokół osi „lewo”: nos w górę = +
  obrot = -g_gora;          // obrót wokół osi „góra”: w prawo = +

  // Filtr dla członu D: wycina drgania ramy, zanim trafią na silniki.
  float k_d = 1;
  if (filtr_d_hz > 0) k_d = dt / (dt + 1.0 / (2 * PI * filtr_d_hz));
  vd_przechyl += k_d * (v_przechyl - vd_przechyl);
  vd_pochyl += k_d * (v_pochyl - vd_pochyl);

  // Kąty z akcelerometru (grawitacja pokazuje, gdzie jest dół).
  float przechyl_akc = atan2(a_lewo, a_gora) * RAD_TO_DEG;
  float pochyl_akc = atan2(a_przod, sqrt(a_lewo * a_lewo + a_gora * a_gora)) * RAD_TO_DEG;

  // Filtr komplementarny: żyroskop na szybkie zmiany, akcelerometr pilnuje,
  // żeby kąt nie „odpłynął”.
  przechyl_filtr = ALFA * (przechyl_filtr + v_przechyl * dt) + (1 - ALFA) * przechyl_akc;
  pochyl_filtr = ALFA * (pochyl_filtr + v_pochyl * dt) + (1 - ALFA) * pochyl_akc;
  przechyl = przechyl_filtr - przechyl0;
  pochylenie = pochyl_filtr - pochylenie0;
  return true;
}

// Dron leży płasko i nieruchomo: liczymy zero żyroskopu i zapamiętujemy poziom.
bool kalibruj() {
  Serial.println("Kalibracja: dron płasko i NIERUCHOMO przez ok. 2 s...");
  const int N = 400;
  double sg[3] = {0, 0, 0}, sa[3] = {0, 0, 0};
  float gmin[3] = {1e9, 1e9, 1e9}, gmax[3] = {-1e9, -1e9, -1e9};
  int ile = 0;
  for (int n = 0; n < N; n++) {
    int16_t s[7];
    if (czytajSurowe(s)) {
      for (int k = 0; k < 3; k++) {
        float gk = s[k + 4] / LSB_NA_ST;
        sg[k] += gk;
        sa[k] += s[k] / LSB_NA_G;
        gmin[k] = min(gmin[k], gk);
        gmax[k] = max(gmax[k], gk);
      }
      ile++;
    }
    delay(2);
  }
  if (ile < N / 2) {
    Serial.println("Za mało odczytów z MPU6050 – sprawdź kabel I2C.");
    return false;
  }
  for (int k = 0; k < 3; k++) {
    if (gmax[k] - gmin[k] > RUCH_ST) {
      Serial.println("Dron się ruszał. Połóż go spokojnie i wpisz u jeszcze raz.");
      return false;
    }
  }
  float a[3];
  for (int k = 0; k < 3; k++) {
    bias[k] = sg[k] / ile;
    a[k] = sa[k] / ile;
  }
  float a_przod = osCzujnika(a, OS_PRZOD), a_lewo = osCzujnika(a, OS_LEWO), a_gora = osCzujnika(a, OS_GORA);
  if (a_gora < 0.8) {
    Serial.println("Oś GÓRA się nie zgadza: w górę czujnik widzi " + String(a_gora, 2) +
                   " g zamiast ok. 1 g. Sprawdź OS_GORA.");
    return false;
  }
  przechyl_filtr = atan2(a_lewo, a_gora) * RAD_TO_DEG;
  pochyl_filtr = atan2(a_przod, sqrt(a_lewo * a_lewo + a_gora * a_gora)) * RAD_TO_DEG;
  przechyl0 = przechyl_filtr;
  pochylenie0 = pochyl_filtr;
  if (fabs(przechyl0) > 10 || fabs(pochylenie0) > 10) {
    Serial.println("Uwaga: czujnik jest przechylony o " + String(przechyl0, 1) + "° / " +
                   String(pochylenie0, 1) + "°. Ten stan traktuję jako poziom.");
  }
  return true;
}

// ================== AUTOSTROJENIE (komenda a) ==================
// Test przekaźnikowy (Åström–Hägglund). Zamiast PID-a badana oś dostaje
// poprawkę +h albo –h, zależnie od tego, w którą stronę dron jest przechylony.
// Dron zaczyna się równo huśtać. Z wielkości wahań a [°] i ich okresu Tu [s]
// liczymy Ku = 4h / (π·a) – takie Kp, przy którym dron sam by się rozhuśtał –
// a z Ku i Tu nastawy (reguła Zieglera–Nicholsa, stałe AT_KP, AT_KI, AT_KD).
// Druga oś w tym czasie normalnie trzyma się na PID-zie.

void autoOsStart(int os) {
  at_os = os;
  float kat = przechyl;
  if (os == 1) kat = pochylenie;
  at_znak = 1;
  if (kat > 0) at_znak = -1;     // pchamy w stronę poziomu
  at_cykl = 0;
  at_suma_a = 0;
  at_suma_t = 0;
  at_t_cyklu = millis();
  at_t_przel = millis();
  at_min = kat;
  at_max = kat;
  // Zaczynamy od poprawki, którą całka już wypracowała (np. na ciągnący kabel).
  at_bias = Ki * calka_r;
  if (os == 1) at_bias = Ki * calka_p;
  at_bias = constrain(at_bias, -KOREKTA_MAX / 2, KOREKTA_MAX / 2);
  Serial.println("Autostrojenie - " + String(NAZWY_OSI[os]) + ", huśtam...");
}

void autoKoniec(String powod) {
  if (at_os == 0) calka_r = 0;   // całka badanej osi zebrała huśtanie – od nowa
  if (at_os == 1) calka_p = 0;
  at_os = -1;
  Serial.println("Autostrojenie przerwane - " + powod + " Nastawy bez zmian.");
}

// Obie osie (albo pierwsza) zmierzone: liczymy nastawy.
void autoWynik() {
  int os = at_os;
  float a = at_suma_a / AT_CYKLE_POMIAR;
  float Tu = at_suma_t / AT_CYKLE_POMIAR;
  float Ku = 4 * at_h / (PI * a);   // bez poprawki na histerezę – wychodzi ostrożniej
  if (a < 2 * AT_HIST) Serial.println("Uwaga: bardzo małe wahania - wynik mniej pewny. Spróbuj a " + String(at_h * 1.5, 1) + ".");
  at_Kp[os] = AT_KP * Ku;
  at_Ki[os] = AT_KI * Ku / Tu;
  at_Kd[os] = AT_KD * Ku * Tu;
  at_bias_os[os] = at_bias;
  Serial.println(String(NAZWY_OSI[os]) + " -> wahania ±" + String(a, 1) + "°, okres " + String(Tu, 2) +
                 "s, Ku=" + String(Ku, 3) + " -> Kp=" + String(at_Kp[os], 3) + " Ki=" + String(at_Ki[os], 3) +
                 " Kd=" + String(at_Kd[os], 3) + ", stała poprawka " + String(at_bias, 1) + "%");
  if (os == 0) {
    // Przechył wraca na PID (stare nastawy) z poprawką znalezioną w teście.
    calka_r = 0;
    if (Ki > 0) calka_r = at_bias_os[0] / Ki;
    autoOsStart(1);
    return;
  }
  // Obie osie gotowe. Nastawy są wspólne – bierzemy ostrożniejsze (mniejsze).
  Kp = min(at_Kp[0], at_Kp[1]);
  Ki = min(at_Ki[0], at_Ki[1]);
  Kd = min(at_Kd[0], at_Kd[1]);
  calka_r = 0;
  calka_p = 0;
  if (Ki > 0) {                  // całka startuje od razu z poprawką z testu (np. na kabel)
    calka_r = at_bias_os[0] / Ki;
    calka_p = at_bias_os[1] / Ki;
  }
  at_os = -1;
  Serial.println("AUTOSTROJENIE GOTOWE - nowe nastawy działają od razu.");
  wypiszNastawy();
  Serial.println("Żeby zostało po resecie, wklej do KONFIGURACJI:");
  Serial.println("float Kp = " + String(Kp, 3) + ";");
  Serial.println("float Ki = " + String(Ki, 3) + ";");
  Serial.println("float Kd = " + String(Kd, 3) + ";");
  Serial.println("Trzęsie? Zmniejsz p i d o 1/3. Wolno wraca do poziomu? Zwiększ p.");
}

// Koniec jednego pełnego wahnięcia (nr = 1, 2, ...): t [s] okres, a [°] wahania.
void autoCykl(int nr, float t, float a) {
  if (nr <= AT_CYKLE_ROZBIEG) {
    Serial.println("  rozbieg " + String(nr) + "/" + String(AT_CYKLE_ROZBIEG) + " ±" + String(a, 1) + "°");
    return;
  }
  at_suma_a += a;
  at_suma_t += t;
  int ile = nr - AT_CYKLE_ROZBIEG;
  Serial.println("  pomiar " + String(ile) + "/" + String(AT_CYKLE_POMIAR) + " ±" + String(a, 1) +
                 "°, okres " + String(t, 2) + "s");
  if (ile >= AT_CYKLE_POMIAR) autoWynik();
}

// Jeden krok testu (200 razy na sekundę). Zwraca poprawkę [%] dla badanej osi.
float autoKrok(float dt) {
  int os = at_os;
  float kat = przechyl;
  if (os == 1) kat = pochylenie;
  unsigned long teraz = millis();
  if (fabs(kat) > AT_KAT_MAX) {
    autoKoniec("wahania ponad " + String(AT_KAT_MAX, 0) + "°. Spróbuj słabiej, np. a " + String(at_h / 2, 1) + ".");
    return 0;
  }
  if (teraz - at_t_przel > AT_CZEKAJ_MS) {
    autoKoniec("dron się nie huśta. Spróbuj mocniej, np. a " + String(at_h * 1.5, 1) + ".");
    return 0;
  }
  float e = -kat;                // błąd: chcemy 0°
  // Powolna całka przesuwa środek huśtania – kompensuje stałe ciągnięcie (kabel).
  at_bias = constrain(at_bias + AT_BIAS_KI * e * dt, -KOREKTA_MAX / 2, KOREKTA_MAX / 2);
  at_min = min(at_min, kat);
  at_max = max(at_max, kat);
  if (at_znak < 0 && e > AT_HIST) {          // przełączamy na +: koniec jednego wahnięcia
    at_znak = 1;
    float t = (teraz - at_t_cyklu) / 1000.0;
    float a = (at_max - at_min) / 2;
    at_cykl++;
    at_t_cyklu = teraz;
    at_t_przel = teraz;
    at_min = kat;
    at_max = kat;
    if (at_cykl > 1) autoCykl(at_cykl - 1, t, a);   // pierwsze przełączenie tylko zaczyna liczenie
    if (at_os != os) return 0;                      // ta oś właśnie się skończyła
  } else if (at_znak > 0 && e < -AT_HIST) {   // przełączamy na –
    at_znak = -1;
    at_t_przel = teraz;
  }
  return constrain(at_bias + at_znak * at_h, -KOREKTA_MAX, KOREKTA_MAX);
}

// ================== REGULATOR ==================
void steruj(float dt) {
  if (!uzbrojony) return;
  if (fabs(przechyl) > KAT_MAX || fabs(pochylenie) > KAT_MAX) {
    stop("przechył większy niż KAT_MAX");
    return;
  }
  if (CZAS_MAX_MS > 0 && millis() - czas_uzbrojenia > CZAS_MAX_MS) {
    stop("minął CZAS_MAX lotu");
    return;
  }

  // Gaz rampą.
  float krok = RAMPA_GAZU * dt;
  if (gaz < gaz_zadany) gaz = min(gaz + krok, gaz_zadany);
  else gaz = max(gaz - krok, gaz_zadany);

  float R = 0, P = 0, Y = 0;   // poprawki: przechyl, pochylenie, obrót [%]
  if (gaz >= PROG_PID) {
    float blad_r = 0 - przechyl;       // chcemy 0° (poziom)
    float blad_p = 0 - pochylenie;
    calka_r += blad_r * dt;
    calka_p += blad_p * dt;
    if (Ki > 0) {                      // anti-windup: całka nie urośnie w nieskończoność
      calka_r = constrain(calka_r, -KOREKTA_CALKI / Ki, KOREKTA_CALKI / Ki);
      calka_p = constrain(calka_p, -KOREKTA_CALKI / Ki, KOREKTA_CALKI / Ki);
    }
    // D liczymy z prędkości obrotu (żyroskop) – bez szarpnięcia przy zmianie zadanej.
    R = Kp * blad_r + Ki * calka_r - Kd * vd_przechyl;
    P = Kp * blad_p + Ki * calka_p - Kd * vd_pochyl;
    Y = -Kp_yaw * obrot;               // hamujemy obrót wokół pałąka
    R = constrain(R, -KOREKTA_MAX, KOREKTA_MAX);
    P = constrain(P, -KOREKTA_MAX, KOREKTA_MAX);
    Y = constrain(Y, -KOREKTA_YAW_MAX, KOREKTA_YAW_MAX);
    // Autostrojenie: badana oś zamiast PID-a dostaje „huśtanie”.
    if (at_os >= 0) {
      int os = at_os;
      float u = autoKrok(dt);
      if (at_os == os) {           // test tej osi trwa dalej (nie skończył się w tym kroku)
        if (os == 0) R = u;
        else P = u;
      }
    }
  } else {
    calka_r = 0;                       // dron stoi – nie zbieramy błędów
    calka_p = 0;
  }

  // MIKSER: R > 0 podnosi lewą stronę (prawa w dół), P > 0 podnosi nos,
  // Y > 0 obraca w prawo (przyspieszają śmigła CCW: M2, M4).
  float m[4];
  m[0] = gaz + R + P - Y;   // M1 przód-lewy  CW
  m[1] = gaz - R + P + Y;   // M2 przód-prawy CCW
  m[2] = gaz - R - P - Y;   // M3 tył-prawy   CW
  m[3] = gaz + R - P + Y;   // M4 tył-lewy    CCW

  // Brakuje miejsca na poprawkę? Przesuwamy wszystkie silniki razem –
  // poziom jest ważniejszy niż dokładny gaz.
  float naj = m[0], najmn = m[0];
  for (int i = 1; i < 4; i++) {
    naj = max(naj, m[i]);
    najmn = min(najmn, m[i]);
  }
  if (naj > MAX_MOC) {
    for (int i = 0; i < 4; i++) m[i] -= naj - MAX_MOC;
  } else if (najmn < 0) {
    float dodaj = min(-najmn, MAX_MOC - naj);
    for (int i = 0; i < 4; i++) m[i] += dodaj;
  }
  for (int i = 0; i < 4; i++) wyslijMoc(i, m[i]);
}

// ================== TEST KOLEJNOŚCI SILNIKÓW (komenda t) ==================
const char *GDZIE[4] = {"przód-lewy", "przód-prawy", "tył-prawy", "tył-lewy"};
const char *KIERUNEK[4] = {"zgodnie z zegarem (CW)", "przeciwnie do zegara (CCW)",
                           "zgodnie z zegarem (CW)", "przeciwnie do zegara (CCW)"};

// Ostatnia komenda z Serial Monitora (czyta ją czytajKomende niżej).
char komenda = 0;
float komenda_liczba = 0;
String linia = "";
bool czytajKomende();

// Czeka ms milisekund. Działa tylko x i BOOT. False = był STOP.
bool czekajTest(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    if (czytajKomende()) {
      if (komenda == 'x') stop("komenda x");
      else Serial.println("Trwa test silników – x przerywa.");
    }
    if (uzbrojony && digitalRead(PIN_STOP) == LOW) stop("przycisk BOOT");
    if (!uzbrojony) return false;
    delay(5);
  }
  return true;
}

void testKolejnosci() {
  Serial.println("TEST KOLEJNOŚCI. Patrz z góry, który silnik się kręci i w którą stronę.");
  for (int i = 0; i < 4; i++) wyslijMoc(i, 0);
  for (int i = 0; i < 4; i++) {
    Serial.println("M" + String(i + 1) + " (" + GDZIE[i] + ") – powinien kręcić się " + KIERUNEK[i]);
    wyslijMoc(i, MOC_TESTU_T);
    bool dalej = czekajTest(2000);
    wyslijMoc(i, 0);
    if (!dalej || !czekajTest(1000)) return;
  }
  Serial.println("Test skończony. Coś się nie zgadza? Zamień przewody sygnałowe (kolejność)");
  Serial.println("albo dwa przewody silnika (kierunek). Potem t jeszcze raz.");
}

// ================== KOMENDY Z SERIAL MONITORA ==================
// Jak w lekcjach: litera + liczba, np. "p 0.5". Sama liczba = gaz.
// "x" i spacja działają od razu.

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
        komenda = 'g';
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

void wypiszNastawy() {
  Serial.println("Kp=" + String(Kp, 3) + "  Ki=" + String(Ki, 3) + "  Kd=" + String(Kd, 3) +
                 "  Kp_yaw=" + String(Kp_yaw, 3) + "  MAX_MOC=" + String(MAX_MOC, 0) + "%" +
                 "  filtrD=" + String(filtr_d_hz, 0) + "Hz  ESC=" + String(esc_hz) + "Hz");
}

void uzbroj() {
  if (uzbrojony) return;
  unsigned long czekaj = CZAS_STARTU_ESC_MS;     // po włączeniu: ESC się uruchamiają
  if (po_stopie) czekaj = CZAS_PO_STOP_MS;       // po STOP: silniki mają stanąć
  unsigned long minelo = millis() - czas_zera;
  if (minelo < czekaj) {
    Serial.println("Chwila! Wpisz u za " + String((czekaj - minelo) / 1000.0, 1) + " s.");
    return;
  }
  // Kalibracja tylko za pierwszym razem (i po k albo o). Po locie u uzbraja od razu.
  if (!skalibrowany) {
    if (!kalibruj()) return;
    skalibrowany = true;
  } else if (fabs(przechyl) > KAT_MAX || fabs(pochylenie) > KAT_MAX) {
    Serial.println("Dron jest przechylony (" + String(przechyl, 0) + "° / " + String(pochylenie, 0) +
                   "°). Wyprostuj go i wpisz u.");
    return;
  }
  gaz = 0;
  gaz_zadany = 0;
  calka_r = 0;
  calka_p = 0;
  uzbrojony = true;
  czas_uzbrojenia = millis();
  czas_petli = micros();
  czas_imu = millis();
  Serial.println("UZBROJONY! Uwaga na śmigła. Gaz: g 30, g 40 ... STOP: x.");
  pokazStan();
}

void obsluzKomende() {
  float v = komenda_liczba;
  if (komenda == 'x') {
    stop("komenda x");
  } else if (komenda == 'u') {
    uzbroj();
  } else if (komenda == 'k') {
    if (uzbrojony) Serial.println("Najpierw x (rozbrój), potem k.");
    else {
      skalibrowany = kalibruj();
      if (skalibrowany) Serial.println("Kalibracja OK. u = uzbrój (już bez kalibracji).");
      else Serial.println("Kalibracja nieudana – następne u zrobi ją od nowa.");
      czas_petli = micros();       // kalibracja trwała ok. 2 s
    }
  } else if (komenda == 'g') {
    if (!uzbrojony) {
      Serial.println("Najpierw uzbrój: wpisz u");
    } else {
      if (at_os >= 0) autoKoniec("zmieniłeś gaz.");
      gaz_zadany = constrain(v, 0, MAX_MOC);
      Serial.println("Gaz -> " + String(gaz_zadany, 0) + "%");
    }
  } else if (komenda == 'a') {
    if (!uzbrojony || gaz < PROG_PID) {
      Serial.println("Najpierw u i g (gaz, przy którym dron wisi na pałąku), potem a.");
    } else if (gaz != gaz_zadany) {
      Serial.println("Poczekaj, aż gaz dojdzie do zadanego, potem a.");
    } else if (at_os >= 0) {
      Serial.println("Autostrojenie już trwa. x = STOP.");
    } else {
      at_h = AT_H;
      if (v > 0) at_h = constrain(v, 1, KOREKTA_MAX);
      Serial.println("AUTOSTROJENIE: huśtam drona ±" + String(at_h, 0) +
                     "% - najpierw na boki, potem przód-tył (ok. 10-20 s na oś). x = STOP.");
      autoOsStart(0);
    }
  } else if (komenda == 'p') {
    Kp = max(v, 0.0f);
    wypiszNastawy();
  } else if (komenda == 'i') {
    Ki = max(v, 0.0f);
    calka_r = 0;
    calka_p = 0;
    wypiszNastawy();
  } else if (komenda == 'd') {
    Kd = max(v, 0.0f);
    wypiszNastawy();
  } else if (komenda == 'y') {
    Kp_yaw = max(v, 0.0f);
    wypiszNastawy();
  } else if (komenda == 'f') {
    filtr_d_hz = constrain(v, 0.0f, 100.0f);
    if (filtr_d_hz > 0) Serial.println("Filtr D: " + String(filtr_d_hz, 0) + " Hz (mniej = gładziej, ale później).");
    else Serial.println("Filtr D wyłączony (jak w starej wersji).");
  } else if (komenda == 'e') {
    int hz = (int)v;
    if (uzbrojony) Serial.println("Najpierw x (rozbrój), potem e.");
    else if (hz < 50 || hz > 400) Serial.println("ESC teraz: " + String(esc_hz) + " Hz. Zmiana: e 50 / e 100 / e 200 (50-400).");
    else {
      ustawEscHz(hz);
      czas_petli = micros();
    }
  } else if (komenda == 't') {
    if (!uzbrojony) {
      Serial.println("Najpierw uzbrój: wpisz u");
    } else if (gaz > 0 || gaz_zadany > 0) {
      Serial.println("Najpierw g 0 i poczekaj, aż silniki staną.");
    } else {
      testKolejnosci();
      czas_petli = micros();       // test trwał kilka sekund – regulator startuje od nowa
      czas_imu = millis();
      czas_uzbrojenia = millis();
    }
  } else if (komenda == 'o') {
    if (uzbrojony) Serial.println("Najpierw x (rozbrój), potem o.");
    else {
      wykres = false;              // instrukcje i wynik mają zostać na ekranie
      tekst = false;
      wykryjOrientacje();
      Serial.println("Wykres wyłączony, żeby wynik nie uciekł. w = włącz wykres.");
      czas_petli = micros();
    }
  } else if (komenda == 'w') {
    int n = (int)v;
    if (n == 0) {
      wykres = !wykres;
      Serial.println(wykres ? "Wykres włączony." : "Wykres wyłączony. w = włącz.");
    } else if (n >= 1 && n <= 5) {
      pokaz[n - 1] = !pokaz[n - 1];
      wykres = true;
      wypiszUstawieniaWykresu();
    } else {
      wypiszUstawieniaWykresu();
    }
    if (wykres) tekst = false;     // wykres i raport tekstem naraz się pomieszają
  } else if (komenda == 'r') {
    tekst = !tekst;
    if (tekst) {
      wykres = false;
      Serial.println("Raport co 0.1 s: kąty wg drona i poprawka z całki. r = wyłącz.");
    } else {
      Serial.println("Raport wyłączony. w = włącz wykres.");
    }
  } else if (komenda == 'n') {
    Serial.println("Komendy: o = wykryj mocowanie czujnika, u = uzbrój (pierwsze u z kalibracją), k = kalibracja od nowa, a = autostrojenie PID (a 8 = mocniej), t = test silników, w = wykres wł./wył., w 1..5 = jedna linia wykresu, r = raport kątów i szumu tekstem co 0.1 s, f 20 = filtr D [Hz], e 100 = częstotliwość ESC [Hz], x = STOP, g 50 = gaz, p/i/d/y <liczba> = nastawy");
    wypiszNastawy();
  } else {
    Serial.println("Znam komendy: o, u, k, a, t, w, r, x, g <gaz>, p, i, d, y, f, e <liczba>, n");
  }
}

void wypiszUstawieniaWykresu() {
  String t = "Wykres (w 1..5 przełącza):";
  for (int k = 0; k < 5; k++) {
    t += "  " + String(k + 1) + " " + NAZWY_WYKRESU[k] + (pokaz[k] ? " [wł.]" : " [wył.]");
  }
  Serial.println(t);
}

// Dopisuje do linii wykresu jedną wartość „nazwa:liczba”, z przecinkiem przed nią,
// jeśli to nie pierwsza wartość w linii.
void pole(const String &nazwa, float wartosc, int miejsca, bool &pierwsze) {
  if (!pierwsze) Serial.print(",");
  pierwsze = false;
  Serial.print(nazwa);
  Serial.print(":");
  Serial.print(wartosc, miejsca);
}

// Linia dla Serial Plottera – tylko wybrane wartości.
void wypisz() {
  if (tekst) {                   // raport tekstem (komenda r): co wg drona jest poziomem
    if (millis() - czas_wypisu < CO_ILE_TEKST_MS) return;
    czas_wypisu = millis();
    float szum = 0;              // [°/s] szum żyroskopu od ostatniego raportu
    if (szum_ile > 0) szum = sqrt(szum_suma / szum_ile / 2);
    szum_suma = 0;
    szum_ile = 0;
    Serial.println("na boki " + String(przechyl, 1) + "°   przód-tył " + String(pochylenie, 1) +
                   "°   | całka: na boki " + String(Ki * calka_r, 1) + "%  przód-tył " +
                   String(Ki * calka_p, 1) + "% (max " + String(KOREKTA_CALKI, 0) + "%)" +
                   "   | szum żyro " + String(szum, 2) + "°/s   I2C błędy " + String(bledy_i2c) +
                   " skoki " + String(skoki) + " resety " + String(resety_mpu));
    return;
  }
  if (!wykres) return;
  if (millis() - czas_wypisu < CO_ILE_WYPIS_MS) return;
  czas_wypisu = millis();
  bool pierwsze = true;
  if (pokaz[0]) pole("przechyl", przechyl, 1, pierwsze);
  if (pokaz[1]) pole("pochylenie", pochylenie, 1, pierwsze);
  if (pokaz[2]) pole("obrot", obrot, 1, pierwsze);
  if (pokaz[3]) pole("gaz", gaz, 0, pierwsze);
  if (pokaz[4]) {
    for (int i = 0; i < 4; i++) pole("M" + String(i + 1), moc[i], 0, pierwsze);
  }
  if (!pierwsze) Serial.println();   // nic nie wybrane = nic nie wypisujemy
}

void setup() {
  silnikiNaZero();           // NAJPIERW silniki na 0!
  silnikiStart();            // od razu impulsy „stop” – ESC się uzbrajają
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT && ARDUINO_USB_MODE
  // Gdy komputer nie odbiera (zamknięty Serial Monitor), wypis ma przepaść,
  // a nie zatrzymać regulator w oczekiwaniu.
  Serial.setTxTimeoutMs(0);
#endif
  delay(1000);
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000);     // kabel I2C ok. 1 m
  Wire.setTimeOut(50);
  while (!mocowanieOk()) {
    Serial.println("Błąd w OS_PRZOD / OS_LEWO / OS_GORA: przód × lewo musi dać górę. Popraw konfigurację.");
    delay(2000);
  }
  while (!mpuStart()) {
    Serial.println("Nie widzę MPU6050 (0x68). Sprawdź kabel I2C.");
    delay(2000);
  }
  Serial.println("STABILIZACJA. Najpierw o (mocowanie czujnika), potem sprawdź znaki, u, g 30 ... Pomoc: n");
  wypiszNastawy();
  czas_petli = micros();
  czas_imu = millis();
}

void loop() {
  if (czytajKomende()) obsluzKomende();
  if (uzbrojony && digitalRead(PIN_STOP) == LOW) stop("przycisk BOOT");

  unsigned long teraz = micros();
  if (teraz - czas_petli < OKRES_US) return;
  float dt = (teraz - czas_petli) / 1000000.0;
  czas_petli = teraz;
  if (dt > 0.05) dt = 0.05;

  if (czytajIMU(dt)) {
    czas_imu = millis();
  } else if (uzbrojony && millis() - czas_imu > 50) {
    stop("brak odczytu z MPU6050 dłużej niż 50 ms");
  }
  steruj(dt);
  wypisz();
  sprawdzMPU();
}
