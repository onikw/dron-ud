/*
 * Symulator drona na prowadnicy (tylko góra–dół).
 *
 * Regulator i komendy działają DOKŁADNIE jak w szkicu L09_trzymaj_wysokosc:
 * te same liczby, te same jednostki, te same komunikaty. Dzięki temu nastawy
 * znalezione tutaj można wpisać w prawdziwym dronie (choć dron zawsze
 * zachowa się trochę inaczej – i o to chodzi w zadaniach).
 *
 * Fizyka jest uproszczona: ciąg rośnie z kwadratem mocy, kabel dokłada
 * ciężar, prowadnica ma tarcie, silniki rozpędzają się z opóźnieniem,
 * laser ma szum. Rysunek i obsługa są w js/rysunki.js (R.symulator).
 */
(function (glob) {
  "use strict";

  // ---- stałe jak w L09 ----
  var MAX_MOC = 85, RAMPA = 100;
  var WYSOKOSC_MAX = 300, CZAS_MAX = 60, WYSOKOSC_ZIEMI = 60, SUMA_MAX = 10000;
  var CZAS_STARTU_ESC = 3, CO_ILE_POMIAR = 0.033;

  // ---- fizyka (wymyślone, ale podobne do drona z zajęć) ----
  var G = 9810;               // [mm/s²]
  var DT = 0.005;             // krok symulacji [s]
  var LASER_ZERO = 45;        // tyle laser pokazuje, gdy dron stoi na podstawie [mm]
  var SUFIT = 350;            // koniec prowadnicy (wysokość nad podstawą) [mm]
  var TAU_SILNIKA = 0.08;     // jak szybko silnik dochodzi do zadanej mocy [s]
  var TLUMIENIE = 2.0;        // opór powietrza i śmigieł [1/s]
  var TARCIE_SPOCZYNKOWE = 0.03, TARCIE_RUCHOWE = 0.015;   // ułamek ciężaru
  var KABEL_NA_METR = 0.15;   // tyle ciężaru dokłada kabel na każdy metr wysokości
  var SPINACZ = 0.04;         // jeden spinacz = 4% ciężaru drona
  var SZUM_MM = 2.5;          // szum lasera (odchylenie standardowe)
  var OPOZNIENIE = 0.1;       // opóźnienie lasera w trybie „opóźniony laser” [s]
  var HISTORIA_S = 15;
  var ZAWIS_OD = 52, ZAWIS_ILE = 6;   // moc zawisu losowana z 52–58% (prawdziwy dron: ok. 55%)

  function constrain(x, a, b) { return x < a ? a : x > b ? b : x; }
  function f2(x) { return x.toFixed(2); }           // jak String(float) w Arduino
  function f4(x) { return x.toFixed(4); }           // jak String(float, 4)
  function gauss(los) {
    var u = 1 - los(), v = los();
    return Math.sqrt(-2 * Math.log(u)) * Math.cos(2 * Math.PI * v);
  }

  function nowy(ust) {
    ust = ust || {};
    var los = ust.los || Math.random;
    var tryb = ust.tryb || "pid";
    var s = {
      tryb: tryb,
      opcje: { tarcie: true, kabel: true, szum: true, opoznienie: false, spinacze: 0 },
      log: [], wpisy: 0,                    // wpisy = ile linii napisano (do odświeżania ekranu)
      historia: [],
      zawis: ust.zawis || ZAWIS_OD + ZAWIS_ILE * los(),   // [%] prawdziwa moc zawisu tego drona (tajemnica)
      // stan fizyczny
      t: 0, h: 0, v: 0, moc_silnika: 0, przeszle: [],
      // stan programu (jak zmienne w L09)
      zadana_mm: 150, moc_zawisu: 50, Kp: 0.02, Ki: 0, Kd: 0,
      uzbrojony: false, moc_zadana: 0, moc_teraz: 0,
      czas_zera: -CZAS_STARTU_ESC,         // ESC „działają od dawna” – pierwsze u działa od razu
      czas_uzbrojenia: 0, wysokosc_mm: LASER_ZERO,
      suma_bledow: 0, poprzedni_blad: 0, pierwszy_krok: true,
      do_pomiaru: 0, skok: null
    };

    function pisz(t) { s.log.push(t); s.wpisy++; if (s.log.length > 200) s.log.shift(); }
    function wypiszNastawy() {
      pisz("zadana_mm=" + f2(s.zadana_mm) + "  moc_zawisu=" + f2(s.moc_zawisu) +
        "  Kp=" + f4(s.Kp) + "  Ki=" + f4(s.Ki) + "  Kd=" + f4(s.Kd));
    }
    function ustawWszystkie(m) { s.moc_zadana = constrain(m, 0, MAX_MOC); }
    function stop(powod) {
      s.uzbrojony = false;
      s.moc_zadana = 0;
      s.moc_teraz = 0;
      s.czas_zera = s.t;
      s.skok = null;
      pisz("STOP! Powód: " + powod);
    }
    function uzbroj() {
      if (s.t - s.czas_zera < CZAS_STARTU_ESC) {
        pisz("Chwila! ESC się uruchamiają. Wpisz u za 3 sekundy.");
        return;
      }
      s.uzbrojony = true;
      pisz("UZBROJONY! Uwaga na śmigła.");
    }

    // ---- regulator: kopia regulator() z L09 ----
    function regulator() {
      if (!s.uzbrojony) return;
      if (s.zadana_mm < WYSOKOSC_ZIEMI) {
        ustawWszystkie(0);
        s.suma_bledow = 0;
        s.pierwszy_krok = true;
        return;
      }
      var blad = s.zadana_mm - s.wysokosc_mm;
      if (s.pierwszy_krok) { s.poprzedni_blad = blad; s.pierwszy_krok = false; }
      s.suma_bledow = constrain(s.suma_bledow + blad, -SUMA_MAX, SUMA_MAX);
      var zmiana_bledu = blad - s.poprzedni_blad;
      s.poprzedni_blad = blad;
      var moc = s.moc_zawisu + s.Kp * blad;
      if (s.tryb !== "p") moc += s.Ki * s.suma_bledow + s.Kd * zmiana_bledu;
      ustawWszystkie(moc);
    }
    function bezpieczenstwo() {
      if (!s.uzbrojony) return;
      if (s.wysokosc_mm > WYSOKOSC_MAX) stop("za wysoko (powyżej WYSOKOSC_MAX)");
      else if (s.t - s.czas_uzbrojenia > CZAS_MAX) stop("minął CZAS_MAX lotu");
    }
    function rampa(dt) {
      var cel = s.uzbrojony ? constrain(s.moc_zadana, 0, MAX_MOC) : 0, krok = RAMPA * dt;
      if (s.moc_teraz < cel) s.moc_teraz = Math.min(s.moc_teraz + krok, cel);
      else s.moc_teraz = Math.max(s.moc_teraz - krok, cel);
    }

    // ---- komendy: jak czytajKomende() i obsluzKomende() w L09 ----
    s.komenda = function (linia) {
      linia = String(linia).replace(/[\r\n]/g, "");
      if (!linia.length) return;
      var k = linia.charAt(0), liczba;
      if (k === "x" || k === "X" || k === " ") k = "x";
      if (/[0-9]/.test(k)) { liczba = parseFloat(linia) || 0; k = "m"; }
      else liczba = parseFloat(linia.substring(1)) || 0;   // jak toFloat(): „abc” = 0
      pisz("> " + linia);
      if (/[0-9],[0-9]/.test(linia)) pisz("(Podpowiedź symulatora: Arduino czyta ułamki z kropką: 0.05, nie 0,05.)");
      if (k === "x") stop("komenda x");
      else if (k === "u") {
        s.suma_bledow = 0;
        s.pierwszy_krok = true;
        s.czas_uzbrojenia = s.t;
        s.skok = null;
        uzbroj();
      } else if (k === "h") {
        var nowa = constrain(liczba, 0, WYSOKOSC_MAX - 100);
        s.poprzedni_blad += nowa - s.zadana_mm;
        s.zadana_mm = nowa;
        s.skok = (s.uzbrojony && nowa >= WYSOKOSC_ZIEMI && Math.abs(nowa - s.wysokosc_mm) > 20)
          ? { t0: s.t, od: s.wysokosc_mm, do: nowa, czas: null, przestrzal: 0 } : null;
      } else if (k === "p") s.Kp = liczba;
      else if (k === "i") { s.Ki = liczba; if (s.tryb === "p") pisz("(Na tej stronie wzór ma tylko Kp – Ki dodasz w następnym rozdziale.)"); }
      else if (k === "d") { s.Kd = liczba; if (s.tryb === "p") pisz("(Na tej stronie wzór ma tylko Kp – Kd dodasz w następnym rozdziale.)"); }
      else if (k === "z") s.moc_zawisu = constrain(liczba, 0, MAX_MOC);
      else if (k !== "?") pisz("Znam komendy: u, x, h, p, i, d, z, ?");
      wypiszNastawy();
    };

    // ---- fizyka ----
    function fizyka(dt) {
      var o = s.opcje;
      s.moc_silnika += (s.moc_teraz - s.moc_silnika) * Math.min(1, dt / TAU_SILNIKA);
      var ciag = Math.pow(s.moc_silnika / s.zawis, 2);                       // w ciężarach drona
      var ciezar = 1 + SPINACZ * o.spinacze + (o.kabel ? KABEL_NA_METR * s.h / 1000 : 0);
      var sila = G * (ciag - ciezar);                                           // [mm/s²] bez tarcia
      var a = sila - TLUMIENIE * Math.min(1, ciag) * s.v;
      if (o.tarcie) {
        if (s.v === 0) {
          if (Math.abs(sila) <= TARCIE_SPOCZYNKOWE * G * ciezar) a = 0;       // „przyklejony”
          else a -= (sila > 0 ? 1 : -1) * TARCIE_RUCHOWE * G * ciezar;
        } else a -= (s.v > 0 ? 1 : -1) * TARCIE_RUCHOWE * G * ciezar;
      }
      var v = s.v + a * dt;
      if (o.tarcie && s.v !== 0 && (v > 0) !== (s.v > 0)) v = 0;               // zatrzymał się
      s.v = v;
      s.h += s.v * dt;
      if (s.h <= 0) { s.h = 0; if (s.v < 0) s.v = 0; }
      if (s.h >= SUFIT) { s.h = SUFIT; if (s.v > 0) s.v = 0; }
      s.przeszle.push(s.h);
      if (s.przeszle.length > 60) s.przeszle.shift();
    }

    function pomiar() {
      var o = s.opcje, wstecz = o.opoznienie ? Math.round(OPOZNIENIE / DT) : 0;
      var h = s.przeszle[Math.max(0, s.przeszle.length - 1 - wstecz)] || 0;
      var mm = Math.round(h + LASER_ZERO + (o.szum ? SZUM_MM * gauss(los) : 0));
      s.wysokosc_mm = Math.max(0, mm);
      regulator();
      s.historia.push({ t: s.t, zadana: s.zadana_mm, wys: s.wysokosc_mm, moc: s.moc_teraz, uzbrojony: s.uzbrojony });
      while (s.historia.length && s.historia[0].t < s.t - HISTORIA_S) s.historia.shift();
      var k = s.skok;
      if (k) {
        var kier = k.do > k.od ? 1 : -1;
        if (k.czas === null && (s.wysokosc_mm - (k.od + 0.9 * (k.do - k.od))) * kier >= 0) k.czas = s.t - k.t0;
        k.przestrzal = Math.max(k.przestrzal, (s.wysokosc_mm - k.do) * kier);
      }
    }

    s.krok = function (sek) {
      var n = Math.max(1, Math.round(sek / DT));
      for (var i = 0; i < n; i++) {
        s.t += DT;
        fizyka(DT);
        s.do_pomiaru -= DT;
        if (s.do_pomiaru <= 0) { s.do_pomiaru += CO_ILE_POMIAR; pomiar(); }
        bezpieczenstwo();
        rampa(DT);
      }
    };

    s.stan = function () {
      return { t: s.t, h: s.h, wys: s.wysokosc_mm, zadana: s.zadana_mm, moc: s.moc_teraz, uzbrojony: s.uzbrojony,
        Kp: s.Kp, Ki: s.Ki, Kd: s.Kd, z: s.moc_zawisu };
    };

    // Ostatnie wpisy historii z `sek` sekund.
    function okno(sek) { return s.historia.filter(function (p) { return p.t >= s.t - sek; }); }

    s.wynik = function () {
      var w = { skok: null, blad: null, wahania: null, sredni10: null };
      if (s.skok) w.skok = { od: s.skok.od, do: s.skok.do, czas: s.skok.czas, przestrzal: Math.max(0, s.skok.przestrzal) };
      var o3 = okno(3), o2 = okno(2), o10 = okno(10);
      if (s.uzbrojony && o3.length > 20 && s.zadana_mm >= WYSOKOSC_ZIEMI) {
        var mx = -1e9, mn = 1e9, suma = 0;
        o3.forEach(function (p) { mx = Math.max(mx, p.wys); mn = Math.min(mn, p.wys); });
        o2.forEach(function (p) { suma += p.zadana - p.wys; });
        w.wahania = mx - mn;
        w.blad = suma / o2.length;
      }
      if (s.uzbrojony && s.t - s.czas_uzbrojenia >= 10 && o10.length > 250 &&
          o10.every(function (p) { return p.uzbrojony && p.zadana === s.zadana_mm; })) {
        var sb = 0;
        o10.forEach(function (p) { sb += Math.abs(p.zadana - p.wys); });
        w.sredni10 = sb / o10.length;
      }
      return w;
    };

    s.nowyDron = function () {
      if (s.uzbrojony) stop("nowy dron");
      s.zawis = ZAWIS_OD + ZAWIS_ILE * los();
      s.h = 0; s.v = 0; s.moc_silnika = 0; s.przeszle = [];
      pisz("Nowy dron na prowadnicy. Jego moc zawisu jest inna – znajdź ją!");
    };

    return s;
  }

  var DronSym = { nowy: nowy, MAX_MOC: MAX_MOC, WYSOKOSC_MAX: WYSOKOSC_MAX, LASER_ZERO: LASER_ZERO, SUFIT: SUFIT,
    ZAWIS_OD: ZAWIS_OD, ZAWIS_DO: ZAWIS_OD + ZAWIS_ILE };
  if (typeof module !== "undefined" && module.exports) module.exports = DronSym;
  else glob.DronSym = DronSym;
})(this);
