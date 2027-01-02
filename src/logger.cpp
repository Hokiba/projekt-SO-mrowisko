#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <sys/msg.h>
#include <sys/stat.h>
#include <unistd.h>

#include "common.h"
#include "errors.h"
#include "ipc.h"

// Dopisuje jedn¹ liniê do pliku logu w formacie:
//   [12:30:05] [PID 1234] treœæ wpisu
static void zapisz_linie(int plik, pid_t nadawca, const char* tekst)
{
    char czas[16];
    time_t teraz = time(nullptr);
    tm* lokalny = localtime(&teraz);
    strftime(czas, sizeof(czas), "%H:%M:%S", lokalny);

    char linia[MSG_MAX + 64];
    snprintf(linia, sizeof(linia), "[%s] [PID %d] %s\n", czas, (int)nadawca, tekst);

    // Ca³a linia zapisywana jednym wywo³aniem write()
    if (write(plik, linia, strlen(linia)) == -1) {
        blad("write (log)");
    }
}

int main()
{
    // Ctrl+C w terminalu trafia do wszystkich procesów symulacji naraz.
    // Logger go ignoruje - koñczy pracê dopiero na polecenie procesu
    // g³ównego, ¿eby zapisaæ wszystkie wpisy, tak¿e te o sprz¹taniu.
    signal(SIGINT, SIG_IGN);

    int msgid = msg_pobierz();

    // Katalog na logi - b³¹d EEXIST oznacza, ¿e katalog ju¿ istnieje
    if (mkdir(LOG_DIR, 0700) == -1 && errno != EEXIST) {
        blad_krytyczny("mkdir (logs)");
    }

    int plik = open(LOG_PATH, O_WRONLY | O_CREAT | O_APPEND, 0600);
    if (plik == -1) {
        blad_krytyczny("open (log)");
    }

    zapisz_linie(plik, getpid(), "logger: start");

    Komunikat k;
    while (true) {
        // 0 jako typ = odbierz pierwszy komunikat z kolejki, dowolnego typu
        if (msgrcv(msgid, &k, KOMUNIKAT_ROZMIAR, 0, 0) == -1) {
            if (errno == EINTR) {
                continue;               // przerwane przez sygna³ - czekaj dalej
            }
            if (errno != EIDRM) {       // EIDRM = kolejka usuniêta, koniec
                blad("msgrcv");
            }
            break;
        }

        if (k.mtype == MTYPE_KONIEC) {
            break;
        }

        zapisz_linie(plik, k.nadawca, k.tekst);
    }

    zapisz_linie(plik, getpid(), "logger: koniec");

    if (close(plik) == -1) {
        blad("close (log)");
    }
    return 0;
}