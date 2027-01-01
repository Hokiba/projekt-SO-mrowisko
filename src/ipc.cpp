#include "ipc.h"
#include "errors.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <unistd.h>

// Minimalne prawa dostêpu - odczyt i zapis tylko dla w³aœciciela
static const int PRAWA = 0600;

// Tworzy klucz IPC z katalogu projektu i identyfikatora (litery z common.h).
// Ka¿dy proces wywo³uj¹cy ftok z tymi samymi argumentami dostaje ten sam klucz.
static key_t utworz_klucz(int id)
{
    key_t klucz = ftok(FTOK_SCIEZKA, id);
    if (klucz == -1) {
        blad_krytyczny("ftok");
    }
    return klucz;
}

// Wspólna obs³uga b³êdu przy tworzeniu struktury: jeœli struktura ju¿ istnieje
static void blad_tworzenia(const char* gdzie)
{
    if (errno == EEXIST) {
        fprintf(stderr, "Struktury IPC z poprzedniego uruchomienia nadal istnieja.\n"
            "Sprawdz je poleceniem ipcs i usun przez ipcrm.\n");
    }
    blad_krytyczny(gdzie);
}

int shm_utworz()
{
    // IPC_EXCL - b³¹d, jeœli segment ju¿ istnieje, zamiast u¿ycia starego
    int shmid = shmget(utworz_klucz(FTOK_SHM), sizeof(StanMrowiska),
        IPC_CREAT | IPC_EXCL | PRAWA);
    if (shmid == -1) {
        blad_tworzenia("shmget (tworzenie)");
    }
    return shmid;
}

int shm_pobierz()
{
    int shmid = shmget(utworz_klucz(FTOK_SHM), 0, 0);
    if (shmid == -1) {
        blad_krytyczny("shmget (pobieranie)");
    }
    return shmid;
}

StanMrowiska* shm_dolacz(int shmid)
{
    void* adres = shmat(shmid, nullptr, 0);
    if (adres == (void*)-1) {           // shmat zwraca (void*)-1, a nie nullptr
        blad_krytyczny("shmat");
    }
    return (StanMrowiska*)adres;
}

void shm_odlacz(StanMrowiska* stan)
{
    if (shmdt(stan) == -1) {
        blad("shmdt");
    }
}

void shm_usun(int shmid)
{
    // Segment zostanie faktycznie usuniêty, gdy od³¹czy siê od niego
    // ostatni proces.
    if (shmctl(shmid, IPC_RMID, nullptr) == -1) {
        blad("shmctl IPC_RMID");
    }
}

int sem_utworz()
{
    int semid = semget(utworz_klucz(FTOK_SEM), SEM_LICZBA,
        IPC_CREAT | IPC_EXCL | PRAWA);
    if (semid == -1) {
        blad_tworzenia("semget (tworzenie)");
    }

    // Mutex chroni¹cy stan mrowiska - na starcie otwarty (wartoœæ 1)
    union semun arg;
    arg.val = 1;
    if (semctl(semid, SEM_MUTEX, SETVAL, arg) == -1) {
        blad_krytyczny("semctl SETVAL");
    }
    return semid;
}

int sem_pobierz()
{
    int semid = semget(utworz_klucz(FTOK_SEM), 0, 0);
    if (semid == -1) {
        blad_krytyczny("semget (pobieranie)");
    }
    return semid;
}

void sem_usun(int semid)
{
    // Usuniêcie zestawu budzi wszystkie procesy czekaj¹ce na semaforach
    // (ich semop zwraca b³¹d EIDRM).
    if (semctl(semid, 0, IPC_RMID) == -1) {
        blad("semctl IPC_RMID");
    }
}

// Wykonuje jedn¹ operacjê na semaforze nr. Jeœli czekanie zostanie
// przerwane przez sygna³ (EINTR), operacja jest powtarzana.
static void sem_operacja(int semid, int nr, short zmiana)
{
    sembuf op;               // typ systemowy z <sys/sem.h>, wymagany przez semop
    op.sem_num = (unsigned short)nr;
    op.sem_op = zmiana;
    op.sem_flg = SEM_UNDO;   // system cofnie operacjê, jeœli proces zginie

    while (semop(semid, &op, 1) == -1) {
        if (errno != EINTR) {
            blad_krytyczny("semop");
        }
    }
}

void sem_czekaj(int semid, int nr)
{
    sem_operacja(semid, nr, -1);
}

void sem_sygnalizuj(int semid, int nr)
{
    sem_operacja(semid, nr, +1);
}

int msg_utworz()
{
    int msgid = msgget(utworz_klucz(FTOK_MSG), IPC_CREAT | IPC_EXCL | PRAWA);
    if (msgid == -1) {
        blad_tworzenia("msgget (tworzenie)");
    }
    return msgid;
}

int msg_pobierz()
{
    int msgid = msgget(utworz_klucz(FTOK_MSG), 0);
    if (msgid == -1) {
        blad_krytyczny("msgget (pobieranie)");
    }
    return msgid;
}

void msg_usun(int msgid)
{
    if (msgctl(msgid, IPC_RMID, nullptr) == -1) {
        blad("msgctl IPC_RMID");
    }
}

void loguj(int msgid, const char* tekst)
{
    Komunikat k;
    memset(&k, 0, sizeof(k));
    k.mtype = MTYPE_LOG;
    k.nadawca = getpid();

    // Kopiujemy tekst do komunikatu; snprintf pilnuje rozmiaru tablicy
    snprintf(k.tekst, sizeof(k.tekst), "%s", tekst);

    while (msgsnd(msgid, &k, KOMUNIKAT_ROZMIAR, 0) == -1) {
        if (errno == EINTR) {
            continue;           // przerwane przez sygna³ - ponów wysy³anie
        }
        if (errno != EIDRM) {   // EIDRM = kolejkê ju¿ usuniêto przy koñcu
            blad("msgsnd");     // symulacji, wtedy po prostu nie logujemy
        }
        break;
    }
}