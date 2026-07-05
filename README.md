# Tokovi snaga u polarnim koordinatama

C++ aplikacija za proračun tokova snaga Newton-Raphson metodom u polarnim koordinatama.

Projekt je realizovan korištenjem natID SDK biblioteka. Aplikacija učitava podatke elektroenergetske mreže, formira admitansnu matricu, računa napone i tokove snaga te prikazuje mrežu i konvergenciju postupka.

---

## Osnovna ideja

Napon svakog čvora predstavljen je u polarnom obliku:

\[
\underline{V_i}=V_i e^{j\delta_i}
\]

gdje su:

- \(V_i\) — modul napona čvora,
- \(\delta_i\) — ugao napona čvora.

Za proračun aktivne i reaktivne snage koriste se jednačine:

\[
P_i =
V_i \sum_{j=1}^{n} V_j
\left[
G_{ij}\cos(\delta_i-\delta_j)
+
B_{ij}\sin(\delta_i-\delta_j)
\right]
\]

\[
Q_i =
V_i \sum_{j=1}^{n} V_j
\left[
G_{ij}\sin(\delta_i-\delta_j)
-
B_{ij}\cos(\delta_i-\delta_j)
\right]
\]

Admitansna matrica mreže formira se kao:

\[
Y_{\text{bus}}=G+jB
\]

Matrica Ybus je prikazana u kompleksnom pravougaonom obliku, dok je Newton-Raphson postupak polarni jer su promjenljive stanja moduli napona i uglovi napona.

---

## Tipovi čvorova

| Tip čvora | Poznate veličine | Nepoznate veličine |
|---|---|---|
| SLACK | \(V\), \(\delta\) | \(P\), \(Q\) |
| PV | \(P\), \(V\) | \(\delta\), \(Q\) |
| PQ | \(P\), \(Q\) | \(V\), \(\delta\) |

Vektor nepoznatih promjenljivih sadrži:

- uglove napona svih PV i PQ čvorova;
- module napona svih PQ čvorova.

---

## Implementirane funkcionalnosti

- učitavanje čvorova i grana iz tekstualnih datoteka;
- validacija ulaznih podataka;
- formiranje admitansne matrice \(Y_{\text{bus}}\);
- Newton-Raphson proračun tokova snaga u polarnim koordinatama;
- formiranje Jacobijeve matrice blokova \(H\), \(N\), \(M\) i \(L\);
- proračun modula i uglova napona svih čvorova;
- proračun aktivnih i reaktivnih snaga po čvorovima;
- proračun tokova snaga i gubitaka po granama;
- graf konvergencije na logaritamskoj skali;
- Canvas prikaz elektroenergetske mreže;
- SVG izvoz dijagrama mreže;
- prikaz rezultata kroz kartice:
  - **Proracun**
  - **Rezultati**
  - **Detalji**
  - **Pomoc**

---

## Korištenje natID biblioteka

U numeričkom dijelu projekta korištene su natID strukture:

- `dense::DblMatrix` za matrice \(G\), \(B\), Jacobijevu matricu, vektor odstupanja i korekcioni vektor;
- `sparse::CmplxSolver` za formiranje kompleksne sparse reprezentacije admitansne matrice;
- natID GUI komponente za prozore, tabove, kontrole, Canvas prikaz i SVG izlaz.

Newton-Raphson postupak rješava sistem:

\[
J \Delta x = \Delta f
\]

gdje je:

- \(J\) — Jacobijeva matrica,
- \(\Delta x\) — korekcija promjenljivih stanja,
- \(\Delta f\) — vektor odstupanja snaga.

---

## Struktura projekta

```text
SREES_2026_Osmanbasic_PFPolar
│
├── src
│   ├── data
│   │   ├── bus.txt
│   │   └── branch.txt
│   │
│   ├── res
│   │   ├── network_diagram.svg
│   │   └── power_flow_results.txt
│   │
│   ├── Bus.h
│   ├── Branch.h
│   ├── DataReader.h
│   ├── DataReader.cpp
│   ├── YBusBuilder.h
│   ├── YBusBuilder.cpp
│   ├── PowerFlowSolver.h
│   ├── PowerFlowSolver.cpp
│   ├── PowerFlowView.h
│   ├── PowerFlowNetworkView.h
│   ├── PowerFlowNetworkPanel.h
│   ├── NetworkDiagramWindow.h
│   ├── NetworkDiagramExporter.h
│   ├── NetworkDiagramExporter.cpp
│   ├── ConvergenceGraphView.h
│   ├── ConvergenceGraphPanel.h
│   ├── ConvergenceGraphWindow.h
│   ├── PowerFlowMainWindow.h
│   ├── PowerFlowApplication.h
│   ├── main.cpp
│   └── CMakeLists.txt
│
└── README.md
```

---

## Ulazni podaci

### Čvorovi

Datoteka:

```text
src/data/bus.txt
```

Format jednog reda:

```text
id type V angle Pg Qg Pl Ql
```

gdje su:

- `id` — redni broj čvora;
- `type` — `SLACK`, `PV` ili `PQ`;
- `V` — početni modul napona;
- `angle` — početni ugao napona u radijanima;
- `Pg`, `Qg` — aktivna i reaktivna snaga proizvodnje;
- `Pl`, `Ql` — aktivna i reaktivna snaga potrošnje.

### Grane

Datoteka:

```text
src/data/branch.txt
```

Format jednog reda:

```text
from to R X B
```

gdje su:

- `from`, `to` — početni i krajnji čvor grane;
- `R` — aktivni otpor grane;
- `X` — reaktansa grane;
- `B` — ukupna susceptansa grane.

---

## Testna mreža

Za provjeru rada korištena je mreža sa tri čvora.

```text
1 SLACK 1.06 0 0 0 0 0
2 PV    1.04 0 0.5 0 0.2 0.1
3 PQ    1.00 0 0 0 0.6 0.3
```

Grane su:

```text
1 2 0.02 0.06 0.03
1 3 0.08 0.24 0.025
2 3 0.06 0.18 0.02
```

Za parametre:

```text
epsilon = 0.000001
maksimalan broj iteracija = 20
```

proračun konvergira u četiri iteracije.

| Čvor | Modul napona [pu] | Ugao [°] |
|---|---:|---:|
| 1 | 1.060000 | 0.000000 |
| 2 | 1.040000 | 0.213828 |
| 3 | 0.998045 | -2.737724 |

Historija maksimalnog odstupanja:

| Iteracija | Maksimalno odstupanje |
|---:|---:|
| 1 | \(4.583 \cdot 10^{-1}\) |
| 2 | \(1.123 \cdot 10^{-2}\) |
| 3 | \(1.618 \cdot 10^{-5}\) |
| 4 | \(3.457 \cdot 10^{-11}\) |

---

## Pokretanje projekta

Projekt se otvara kao CMake projekt u Visual Studio okruženju.

1. Otvoriti folder projekta u Visual Studio.
2. Sačekati da se CMake konfiguracija završi.
3. Izabrati konfiguraciju, na primjer `x64-Debug`.
4. Pokrenuti:

```text
Build > Build All
```

5. Pokrenuti aplikaciju.

U glavnom prozoru mogu se mijenjati:

- putanja do datoteke čvorova;
- putanja do datoteke grana;
- tolerancija epsilon;
- maksimalan broj iteracija;
- automatsko otvaranje prikaza mreže;
- generisanje SVG dijagrama.

---

## Rezultati aplikacije

Nakon proračuna aplikacija omogućava:

- pregled sažetih rezultata;
- prikaz konačnih napona po čvorovima;
- prikaz tokova snaga po granama;
- prikaz admitansne matrice \(Y_{\text{bus}}\);
- Canvas prikaz elektroenergetske mreže;
- graf konvergencije Newton-Raphson metode;
- generisanje SVG dijagrama mreže;
- čuvanje kompletnog izvještaja u datoteku:

```text
src/res/power_flow_results.txt
```

---

## Napomena o kompatibilnosti

Kod ne koristi Windows-specifične C++ API pozive. CMake konfiguracija je podešena tako da se Windows DLL datoteke kopiraju samo na Windows platformi.

Za konačnu potvrdu rada potrebno je da projekat radi na Windows-u i Linux sistemu.