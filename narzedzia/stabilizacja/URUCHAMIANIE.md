# Stabilizacja – uruchamianie i szukanie błędów krok po kroku

Kolejność ma znaczenie: każdy etap sprawdza to, na czym opiera się następny.
Nie przeskakuj – większość „PID źle działa” to w rzeczywistości zasilanie,
kabel, oś czujnika albo znak, którego nikt nie sprawdził.

- ✅ – co ma wyjść
- ❌ – co zrobić, gdy nie wychodzi
- **Etapy 0–3 BEZ ŚMIGIEŁ** (wyjątek: test wibracji 1.5, dron na pałąku)

Serial Monitor zawsze: **115200**, zakończenie linii **„Nowa linia”**.
STOP w każdej chwili: **x** albo **spacja**, albo przycisk **BOOT**.

---

## Etap 0. Sprzęt (zanim cokolwiek wgrasz)

- [ ] **Śmigła zdjęte.**
- [ ] MPU6050 i VL53L0X: SDA → pin 6, SCL → pin 7, 3V3, GND.
- [ ] ESC: sygnały M1..M4 → piny 18, 19, 20, 21. **Masa ESP i ESC wspólna.**
- [ ] Kondensator low-ESR na zasilaniu ESC (B+/B−) – bez niego silniki „podskakują”.
- [ ] Zasilanie ESC 3,5–6 V, najlepiej 4,0–4,2 V. Przewody zasilania grube i krótkie.
- [ ] Kabel I2C: SDA i SCL każdy skręcony z przewodem GND, z dala od przewodów
      silników (silniki szczotkowe mocno sieją zakłóceniami).
- [ ] MPU6050 na kawałku piankowej taśmy dwustronnej: miękko, ale się nie kiwa.
      Przewody do czujnika luźno, nie ciągną za płytkę.
- [ ] Kabel z drona: wychodzi możliwie blisko środka drona i jest przypięty do
      pałąka z luźną pętlą – nie wisi na tyle drona.
- [ ] **Kolejność włączania:** USB → program działa (czerwona dioda) → dopiero
      zasilanie ESC. ESC przy włączeniu muszą widzieć impuls „stop”.

---

## Etap 1. `narzedzia/test_drona` – czujniki, silniki, zasilanie, wibracje

Wgraj `narzedzia/test_drona/test_drona.ino`.

> Uwaga: w kodzie `MOC_TESTU` jest teraz 80% (opis w nagłówku mówi 40%).
> Test `t` i komenda `m` mogą dojść do tej mocy.

### 1.1 Czujniki
✅ Skan I2C pokazuje `0x29 VL53L0X` i `0x68 MPU6050`, potem
`MPU6050: OK, WHO_AM_I = 0x68`.
❌ „nic!” albo BŁĄD → kabel, 3V3/GND, zamienione SDA/SCL. Po poprawce `s`.

### 1.2 Pomiary na żywo (dron leży płasko)
✅ Jedna oś akcelerometru ≈ ±1,00 g (ta, która patrzy w górę), dwie pozostałe ≈ 0.
Żyroskop gx/gy/gz blisko 0 (kilka °/s). Przechylasz drona – liczby się zmieniają.
❌ Stałe zera albo -1 we wszystkich → odczyt I2C nie działa (kabel, zasilanie).

### 1.3 Każdy silnik osobno (bez śmigieł)
`u` (po 3 s od startu), potem `t`.
✅ Kręci się po kolei M1 przód-lewy, M2 przód-prawy, M3 tył-prawy, M4 tył-lewy –
płynnie i równo.
❌ Rusza dopiero przy 100% → w szkicu ma być `#define TRYB_ESC_RC`.
❌ Jeden kanał nie działa → zamień przewody sygnałowe dwóch kanałów: problem idzie
za pinem → ESP/przewód; zostaje przy silniku → ESC albo silnik.

### 1.4 Wszystkie naraz – test zasilania
`m 0 30`, kilka sekund, zmierz napięcie na B+/B− ESC. Potem `x`.
✅ Napięcie nie spada poniżej ok. 3,5 V, silniki kręcą równo, nie „podskakują”.
❌ Pojedynczo działa, razem nie → za słaba przetwornica / za cienkie przewody.
❌ Podskakują → kondensator low-ESR przy ESC.

### 1.5 Wibracje (ZE ŚMIGŁAMI, dron na pałąku)
`u`, `w` (ok. 1,5 min, `x` przerywa).
✅ Oceny OK albo UWAGA. Zapamiętaj wiersz „spokój” i „razem 40%”.
❌ Jeden silnik dużo gorszy od reszty → to śmigło (pęknięte, krzywe, źle osadzone)
albo wygięty wał.
❌ ŹLE przy wszystkich → mocowanie czujnika (pianka, luźne przewody).
❌ Skok tylko przy jednej mocy → rezonans ramy przy tych obrotach.

Zdejmij śmigła przed etapem 2.

---

## Etap 2. `narzedzia/stabilizacja` – pierwsze uruchomienie (bez śmigieł)

Wgraj `narzedzia/stabilizacja/stabilizacja.ino`.
✅ Na starcie: `STABILIZACJA. ...` i linia nastaw
`Kp=... Ki=... Kd=... Kp_yaw=... MAX_MOC=90% filtrD=20Hz ESC=50Hz`.
❌ `Błąd w OS_PRZOD / OS_LEWO / OS_GORA` → popraw osie w KONFIGURACJI (albo
ustaw na 1, 2, 3 i zrób `o`).
❌ `Nie widzę MPU6050` → kabel I2C.
❌ Nic się nie wyświetla → Arduino IDE: *Narzędzia → USB CDC On Boot: Enabled*,
dobry port, 115200.

### 2.1 Kolejność i kierunki silników
Dron płasko i nieruchomo. `u` (pierwsze `u` kalibruje ok. 2 s), potem `t`.
Każdy silnik po kolei 15% przez 2 s.
✅ Kręci się ten z napisem i w dobrą stronę (patrząc z góry):
M1 i M3 zgodnie z zegarem, M2 i M4 przeciwnie.
❌ Zły silnik → zamień przewody sygnałowe. Zły kierunek → zamień dwa przewody
silnika. Potem `t` jeszcze raz. Na koniec `x`.

### 2.2 Osie czujnika (tylko gdy czujnik był przeklejony albo to nowy dron)
`x`, `o` i rób, co każe program: dron płasko, potem podnieś stronę M1–M2.
Program wypisze 3 linie – wklej je do KONFIGURACJI na stałe.
Nasz dron (20.11): `OS_PRZOD = -2`, `OS_LEWO = 1`, `OS_GORA = 3`.
Po `o` wykres jest wyłączony (`w` włącza), a kalibracja skasowana.

### 2.3 Kalibracja poziomu
Postaw drona na naprawdę poziomej podstawie – sprawdź poziomicą w telefonie
(najpierw stół, potem rama wzdłuż i w poprzek; podłóż coś, jeśli trzeba).
Kabel nie może przekrzywiać drona. `x`, `k`, nie ruszaj ok. 2 s.
Potem `r`.
✅ `na boki` i `przód-tył` ≈ 0° (±0,5°).
❌ „Dron się ruszał” → stabilne podłoże, nie dotykaj stołu, `k` jeszcze raz.
❌ „Oś GÓRA się nie zgadza” → `o` (etap 2.2).

Kalibracja jest w RAM – po każdym włączeniu pierwsze `u` kalibruje od nowa,
więc przed pierwszym `u` zawsze połóż drona na tej samej poziomej podstawie.

### 2.4 Znaki kątów
Z włączonym `r` (albo wykresem):
- opuść prawą stronę (M2–M3) → `na boki` rośnie (+)
- podnieś przód (M1–M2) → `przód-tył` rośnie (+)

✅ Zgadza się. ❌ Nie zgadza się → etap 2.2 (`o`).
„Prawa” i „przód” zawsze według napisów M1..M4 na ramie, nie według tego,
z której strony stoisz.

### 2.5 Znaki regulatora – NAJWAŻNIEJSZE, bez śmigieł
`w` (wykres: przechyl, pochylenie, gaz, M1–M4 – Serial Plotter), `u`, `g 25`
(PID działa dopiero od 15% gazu).
- opuść stronę M2–M3 → **M2 i M3 rosną**, M1 i M4 maleją
- podnieś stronę M1–M2 → **M3 i M4 rosną**, M1 i M2 maleją
- (tylko jeśli używasz yaw: `y 0.05`) obróć w prawo patrząc z góry →
  M1 i M3 rosną, M2 i M4 maleją

✅ Zgadza się → można zakładać śmigła.
❌ Odwrotnie → **NIE zakładaj śmigieł.** Regulator z odwrotnym znakiem przewróci
drona. Wróć do 2.1 (kolejność silników) i 2.2 (osie). `x`.

### 2.6 Diagnostyka w spoczynku
Silniki stoją, `r`. Zapisz:
- `szum żyro` – zwykle ułamek °/s. To twój punkt odniesienia.
- `I2C błędy`, `skoki`, `resety` – powinny być 0 i nie rosnąć.

### 2.7 Zakłócenia od silników (bez śmigieł)
`u`, `g 40`, `r`, obserwuj ok. 30 s, potem `x`.
✅ `błędy`, `skoki`, `resety` nie rosną.
❌ `błędy`/`skoki` rosną → zakłócenia na kablu I2C: skręć SDA i SCL z GND, odsuń
od przewodów silników, skróć kabel, ewentualnie ferryt.
❌ `resety` > 0 albo komunikat „MPU6050 stracił ustawienia” → siada zasilanie
czujnika: kondensator 10 µF + 100 nF tuż przy MPU, osobne czyste 3,3 V.

---

## Etap 3. Częstotliwość ESC (bez śmigieł) – warto przed strojeniem

ESC dostają nową wartość 50 razy na sekundę, więc poprawka dociera do silników
nawet po 20 ms. To główny powód, dla którego dron oscyluje już przy małych
nastawach. Szybsze impulsy = szybsza reakcja.

1. `x`, `e 100`, odczekaj 3 s, `u`, `t`, potem `g 30`.
   ✅ Wszystkie silniki ruszają i kręcą równo, `x` je zatrzymuje.
2. To samo z `e 200`.
3. ❌ Którykolwiek silnik nie rusza, szarpie albo dziwnie się zachowuje →
   wróć do ostatniej dobrej wartości (`e 50` zawsze działa – tak mówi dokumentacja ESC).
4. Najlepszą wartość wpisz na stałe do `ESC_HZ` w KONFIGURACJI (po resecie wraca
   `ESC_HZ`).

Nastawy PID stroisz już przy docelowej częstotliwości – po zmianie ESC trzeba
je sprawdzić od nowa.

---

## Etap 4. Pierwszy lot na pałąku (ze śmigłami)

Przed: śmigła dobrze osadzone (CW/CCW na właściwych silnikach), kabel przypięty
do pałąka, nikt nie stoi w płaszczyźnie śmigieł, palec na `x` albo BOOT.

1. `u` (jeśli kalibracja już była – uzbraja od razu), `w` (wykres).
2. `g 30`, `g 40`, potem co 5%, aż dron się uniesie. Zapisz **gaz zawisu**.
3. ✅ Dron trzyma się poziomo, przechyl i pochylenie w okolicy ±2°.
4. `r` w locie – porównaj z etapem 2.6:
   - `szum żyro` kilka razy większy niż w spoczynku → drgania (etap 1.5, pianka pod MPU)
   - `całka` rośnie i się zatrzymuje → wyrównuje kabel / słabszy silnik (dobrze)
   - `całka` stoi na max → kabel ciągnie za mocno, popraw jego prowadzenie
   - `skoki`, `błędy` rosną → etap 2.7

❌ Od razu się przewraca → `x`, wróć do 2.5 (znaki).
❌ Mocno oscyluje → `x`, zmniejsz `p` i `d` o 1/3 (np. `p 0.15`, `d 0.03`).
❌ STOP „przechył większy niż KAT_MAX” → przewrócił się na pałąku; jak wyżej.
Po STOP wystarczy znowu `u` (po 1 s, bez kalibracji).

---

## Etap 5. Strojenie

### 5a. Autostrojenie (najpierw to)
Przy gazie zawisu, gdy gaz już doszedł: `a`.
Program huśta drona najpierw na boki, potem przód–tył (ok. 10–20 s na oś),
wypisuje wynik każdej osi i sam ustawia Kp, Ki, Kd.
- „dron się nie huśta” → `a 8` (mocniej)
- „wahania ponad 20°” → `a 3` (słabiej)
- „bardzo małe wahania – wynik mniej pewny” → mocniej

Czego się spodziewać:

| Wynik | Typowo | Podejrzane |
|---|---|---|
| wahania | ±3–10° | < 2° albo > 15° |
| okres | 0,3–1,5 s | < 0,2 s (to drgania, nie huśtanie) albo > 2 s (pałąk/kabel hamuje) |
| Kp | 0,1–0,3 | > 0,5 albo < 0,05 → powtórz pomiar |
| Kd | 0,02–0,1 | |
| Ki | 0,1–0,5 | |
| stała poprawka | przechył ≈ 0%, pochylenie kilka % (kabel) | > 8% → kabel ciągnie bardzo mocno |

Jeśli osie wychodzą bardzo różne (np. Kp 0,15 i 0,35), dron potrzebuje osobnych
nastaw dla przechyłu i pochylenia – teraz są wspólne i brane są mniejsze.

Porównanie częstotliwości ESC: `a` przy `e 50` i przy `e 200` – krótszy okres
wahań = dron reaguje szybciej i zniesie mocniejsze nastawy.

### 5b. Dostrajanie ręczne
Zmieniaj **jedną** nastawę naraz, o ok. 10–20%, i patrz kilka sekund.

| Co widzisz | Zmień |
|---|---|
| Wolno wraca do poziomu, „pływa” | więcej P (`p 0.27`) |
| Przestrzeliwuje poziom, szybkie bujanie 2–3 razy/s | więcej D (`d 0.06`) albo mniej P |
| Drobne, nerwowe trzęsienie, silniki trzeszczą | mniej D albo mocniejszy filtr D (`f 15`) |
| Stoi stale lekko krzywo | więcej I (`i 0.3`) |
| Wolne, szerokie bujanie (raz na 1–2 s) | mniej I (`i 0.12`) |
| Kręci się wokół pałąka | `y 0.05` |
| `r` pokazuje 0°, a dron wizualnie krzywo | to nie PID – kalibracja (etap 2.3) |

Sprawdzone 20.11 (gaz ok. 45%, ESC 50 Hz): `p 0.25`, `i 0.2`, `d 0.05` – „jako tako”;
`p 0.3 d 0.06` już mocno oscylowało; `p 0.2 d 0.04` za słabo.

### 5c. Filtr członu D (`f`)
D liczone jest z żyroskopu, a żyroskop widzi drgania ramy. Filtr (domyślnie 20 Hz)
wycina je, zanim trafią na silniki – dzięki temu da się dać większe D.
- trzeszczy przy D, które jest potrzebne → `f 15` (gładziej, ale trochę później)
- przy `e 200` możesz spróbować `f 30` (szybciej)
- `f 0` = bez filtra (jak w starej wersji) – do porównania

### 5d. Zapisz na stałe
Po resecie wracają wartości z KONFIGURACJI – wklej tam:
`Kp`, `Ki`, `Kd` (autostrojenie wypisuje gotowe linie), `ESC_HZ`, osie `OS_*`.

---

## Etap 6. Objaw → przyczyna → co zrobić

| Objaw | Najczęstsza przyczyna | Co zrobić |
|---|---|---|
| „Chwila! Wpisz u za … s.” | ESC się uruchamiają / silniki stają | odczekaj, to normalne |
| „Dron się ruszał” | ruch przy kalibracji | stabilne podłoże, nie dotykaj, `k` |
| „Oś GÓRA się nie zgadza” | złe osie | `o` |
| „Dron jest przechylony … Wyprostuj go” | przy `u` przechył > KAT_MAX | postaw prosto, `u` |
| STOP: przechył większy niż KAT_MAX | przewrócił się | znaki (2.5), za mocne nastawy |
| STOP: brak odczytu z MPU6050 > 50 ms | kabel I2C, zakłócenia, zasilanie MPU | etap 2.7, połączenia |
| „MPU6050 stracił ustawienia” | spadek napięcia / zakłócenia | kondensator przy MPU, osobne 3,3 V |
| `skoki`/`błędy` rosną przy silnikach | zakłócenia na kablu I2C | skręcić z GND, odsunąć, skrócić |
| `szum żyro` duży w locie | drgania ramy | pianka pod MPU, śmigła, luźne silniki (1.5) |
| `całka` stoi na max | kabel ciągnie za mocno | prowadzenie kabla (etap 0) |
| stale ciągnie w jedną stronę mimo całki | słabszy silnik/śmigło, krzywy silnik | `test_drona`, `m <nr> 30` każdy osobno |
| jeden silnik stale na 0% albo MAX_MOC | brak zapasu regulacji | słabszy silnik/śmigło, za wysoki gaz zawisu |
| silnik zatrzymuje się w locie | ESC się resetuje (napięcie < 3,5 V) | zasilanie, przewody, kondensator (1.4) |
| szybkie oscylacje przy małych nastawach | opóźnienie ESC, szum w D | etap 3 (`e`), `f`, wytłumienie MPU |
| wolne bujanie | za dużo I | mniej `i` |
| dziwne zachowanie silników po `e` | ESC nie lubi tej częstotliwości | `e 50` |
| autostrojenie przerwane | za słabe / za mocne huśtanie, zmiana gazu | `a 8` / `a 3`, nie zmieniaj gazu w trakcie |

---

## Ściąga komend (`stabilizacja`)

| Komenda | Co robi |
|---|---|
| `x` / spacja / BOOT | STOP |
| `u` | uzbrój (pierwsze `u` z kalibracją; po STOP od razu) |
| `k` | kalibracja od nowa (rozbrojony, dron płasko) |
| `o` | wykryj mocowanie czujnika (rozbrojony) |
| `t` | test kolejności i kierunków silników (po `u`, gaz 0) |
| `g 40` albo `40` | gaz 40% |
| `p` `i` `d` `y` + liczba | nastawy Kp, Ki, Kd, Kp_yaw |
| `a` / `a 8` | autostrojenie (dron wisi na pałąku) / mocniejsze huśtanie |
| `f 20` | filtr członu D w Hz (`f 0` = wyłączony) |
| `e 100` | częstotliwość ESC 50–400 Hz (rozbrojony) |
| `r` | raport tekstem co 0,1 s: kąty, całka, szum, błędy I2C |
| `w` / `w 1..5` | wykres wł./wył. / jedna linia (1 przechyl, 2 pochylenie, 3 obrót, 4 gaz, 5 M1–M4) |
| `n` | pomoc i nastawy |

---

## Gdy prosisz kogoś o pomoc – wyślij

1. linię z `n` (nastawy, filtr D, ESC Hz),
2. kilka linii `r` w spoczynku i kilka w locie,
3. wynik `a` (obie osie),
4. gaz zawisu,
5. opis objawu: która oś, bujanie szybkie czy wolne, stałe przechylenie w którą stronę.
