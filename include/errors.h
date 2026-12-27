#ifndef ERRORS_H
#define ERRORS_H

// Modu³ obs³ugi b³êdów - wspólny dla wszystkich programów symulacji.

// B³¹d krytyczny funkcji systemowej: wypisuje komunikat przez perror()
// (z opisem z errno) i koñczy proces kodem EXIT_FAILURE.
void blad_krytyczny(const char* gdzie);

// B³¹d niekrytyczny: tylko wypisuje komunikat przez perror(),
// program dzia³a dalej
void blad(const char* gdzie);

// Zamienia tekst (np. argument z argv) na liczbê ca³kowit¹ i sprawdza,
// czy mieœci siê w zakresie [min, max].
// Zwraca true i zapisuje wynik w *wynik, jeœli wszystko jest poprawne.
// Zwraca false i wypisuje komunikat dla u¿ytkownika, jeœli tekst nie jest
// liczb¹, zawiera dodatkowe znaki lub wartoœæ jest spoza zakresu.
bool parsuj_int(const char* tekst, const char* nazwa, int min, int max, int* wynik);

#endif