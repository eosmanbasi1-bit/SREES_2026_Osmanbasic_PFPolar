SREES 2026 - Power Flow in Polar Coordinates

Repository:
SREES_2026_Osmanbasic_PFPolar

Autor:
Ajla Bukva

Tema:
Implementacija proračuna tokova snaga u polarnim koordinatama.

Kratak opis:
Projekat implementira Newton-Raphson metodu za proračun tokova snaga u elektroenergetskom sistemu. Ulazni podaci se čitaju iz tekstualnih fajlova bus.txt i branch.txt. Program formira Ybus matricu, računa mismatch vektor, formira Jacobian matricu u polarnim koordinatama i iterativno rješava sistem jednačina dok se ne postigne konvergencija.

Pokretanje:
1. Otvoriti projekat u Visual Studio preko CMake konfiguracije.
2. Provjeriti da je natID SDK dostupan na putanji:
   C:/Users/pc/natID.SDK
3. Build konfiguracija:
   x64-Debug
4. Pokrenuti aplikaciju.
5. U GUI prozoru kliknuti dugme Run Power Flow.

Ulazni fajlovi:
src/data/bus.txt
src/data/branch.txt

Glavni rezultati:
Za testnu mrežu sa 3 čvora Newton-Raphson metoda konvergira u 4 iteracije.

Konačni naponi:
Bus 1: V = 1.060000 pu, angle = 0.000000 deg
Bus 2: V = 1.040000 pu, angle = 0.213828 deg
Bus 3: V = 0.998045 pu, angle = -2.737724 deg

Korištene natID biblioteke:
- natID sparse matrice za Ybus
- natID dense matrice za Jacobian
- natID dense matrice za mismatch vektor
- natID dense solver za sistem J * dx = mismatch
- natID GUI za grafički prikaz rezultata

Napomena:
dTwin plugin nije korišten jer za ovu temu nije potreban. GUI aplikacija je implementirana direktno pomoću natID GUI biblioteke.
