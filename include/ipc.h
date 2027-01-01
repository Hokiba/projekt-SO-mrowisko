#ifndef IPC_H
#define IPC_H

#include <sys/types.h>
#include "common.h"

// Modu³ IPC - tworzenie, pobieranie i usuwanie struktur System V
// u¿ywanych przez symulacjê: pamiêci dzielonej, semaforów i kolejki komunikatów.
//
// Funkcje *_utworz() wywo³uje tylko proces g³ówny (mrowisko) - tworz¹ nowe
// struktury z prawami 0600. Funkcje *_pobierz() wywo³uj¹ procesy potomne -
// otwieraj¹ struktury ju¿ utworzone przez proces g³ówny.
// Ka¿dy b³¹d funkcji systemowej koñczy proces przez blad_krytyczny().

// Pamiêæ dzielona ze stanem mrowiska
int shm_utworz();
int shm_pobierz();
StanMrowiska* shm_dolacz(int shmid);
void shm_odlacz(StanMrowiska* stan);
void shm_usun(int shmid);

// Zestaw semaforów
int  sem_utworz();
int  sem_pobierz();
void sem_usun(int semid);
void sem_czekaj(int semid, int nr);       // operacja P: zmniejsz o 1 lub czekaj
void sem_sygnalizuj(int semid, int nr);   // operacja V: zwiêksz o 1

// Kolejka komunikatów do loggera
int  msg_utworz();
int  msg_pobierz();
void msg_usun(int msgid);

// Wysy³a wpis do loggera.
void loguj(int msgid, const char* tekst);

#endif