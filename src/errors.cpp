#include "errors.h"

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

void blad_krytyczny(const char* gdzie)
{
    // perror dopisuje do tekstu opis b³êdu na podstawie errno,
    char tekst[128];
    snprintf(tekst, sizeof(tekst), "[%d] %s", (int)getpid(), gdzie);
    perror(tekst);
    exit(EXIT_FAILURE);
}

void blad(const char* gdzie)
{
    char tekst[128];
    snprintf(tekst, sizeof(tekst), "[%d] %s", (int)getpid(), gdzie);
    perror(tekst);
}

bool parsuj_int(const char* tekst, const char* nazwa, int min, int max, int* wynik)
{
    if (tekst == nullptr || *tekst == '\0') {
        fprintf(stderr, "Blad: parametr %s jest pusty\n", nazwa);
        return false;
    }

    // strtol ustawia errno = ERANGE, gdy liczba jest za du¿a dla typu long,
    // dlatego trzeba je wyzerowaæ przed wywo³aniem.
    errno = 0;
    char* koniec = nullptr;
    long wartosc = strtol(tekst, &koniec, 10);

    if (errno == ERANGE) {
        fprintf(stderr, "Blad: parametr %s = \"%s\" jest za duzy\n", nazwa, tekst);
        return false;
    }

    // koniec wskazuje pierwszy znak, którego strtol nie przeczyta³.
    // Jeœli nie jest to koniec tekstu, to w argumencie by³y inne znaki
    if (koniec == tekst || *koniec != '\0') {
        fprintf(stderr, "Blad: parametr %s = \"%s\" nie jest liczba calkowita\n", nazwa, tekst);
        return false;
    }

    if (wartosc < min || wartosc > max) {
        fprintf(stderr, "Blad: parametr %s = %ld musi byc z zakresu [%d, %d]\n",
            nazwa, wartosc, min, max);
        return false;
    }

    *wynik = (int)wartosc;
    return true;
}