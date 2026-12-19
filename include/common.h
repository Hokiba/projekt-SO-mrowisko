#ifndef COMMON_H
#define COMMON_H

#include <sys/types.h>

const int MSG_MAX = 256;       // maksymalna d³ugoœæ tekstu w logu

#define PROG_LOGGER "./logger"     // program uruchamiany przez exec()

#define LOG_DIR   "logs"
#define LOG_PATH  "logs/symulacja.log"


#define FTOK_SCIEZKA "."
const int FTOK_SHM = 'M';  // pamiêæ dzielona ze stanem mrowiska 
const int FTOK_SEM = 'S';  // zestaw semaforów
const int FTOK_MSG = 'Q';  // kolejka komunikatów do loggera


// SEM_MUTEX - wartoœæ pocz¹tkowa 1; chroni strukturê StanMrowiska.
enum IndeksSemafora : int {
    SEM_MUTEX = 0,
    SEM_LICZBA = 1
};

union semun {
    int              val;
    struct semid_ds* buf;
    unsigned short* array;
};

class Parametry {
public:
    int M;       // pocz¹tkowa liczba robotnic 
    int K;       // pocz¹tkowa pojemnoœæ spichlerza, K < M/2 
    int Tc;      // [s] maks. czas czekania na wejœcie 
    int Di_min;  // [ms] min. czas pobytu w spichlerzu 
    int Di_max;  // [ms] maks. czas pobytu w spichlerzu
    int Ei_min;  // min. liczba cykli ¿ycia robotnicy
    int Ei_max;  // maks. liczba cykli ¿ycia robotnicy 
    int Tink;    // [s] odstêp miêdzy inkubacjami królowej 
    int Tk;      // [s] czas do koñca po zamkniêciu ostatniego wejœcia 
};

class StanMrowiska {
public:
    Parametry param;      // kopia parametrów dla procesów potomnych 

    int pojemnosc;        // aktualna pojemnoœæ spichlerza (start = K) 
    int pojemnosc_max;    // górny limit = 2*K 
    int w_spichlerzu;     // ile mrówek jest teraz w spichlerzu

    pid_t pid_glowny;     // proces mrowisko
    pid_t pid_loggera;

    int koniec;           // 1 = symulacja siê koñczy
};


const long MTYPE_LOG = 1;  // zwyk³y wpis do logu
const long MTYPE_KONIEC = 2;  // polecenie zakoñczenia pracy loggera 

class Komunikat {
public:
    long  mtype;          // MUSI byæ pierwszym polem i mieæ wartoœæ > 0 
    pid_t nadawca;        // PID procesu, który wys³a³ wpis 
    char  tekst[MSG_MAX]; // treœæ wpisu zakoñczona '\0' 
};

// Rozmiar dla msgsnd/msgrcv - bez pola mtype
const size_t KOMUNIKAT_ROZMIAR = sizeof(Komunikat) - sizeof(long);


#endif