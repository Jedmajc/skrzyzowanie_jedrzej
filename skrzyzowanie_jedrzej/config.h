#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>

/* PODSTAWOWE PARAMETRY SKRZYZOWANIA */

/* Liczba wlotow skrzyzowania [szt.] */
#define DIRECTION_COUNT 4

/* Etykiety kierunkow wlotow zgodne z kolejnoscia enum Direction */
#define DIR_LABELS "NSEW"

/* DOMYSLNE WARTOSCI KONFIGURACJI */

/* Domyslna liczba pasow na kazdym wlocie [pasy] */
#define DEFAULT_LANES_PER_APPROACH 1

/* Domyslne czasy trwania faz sygnalizacji [kroki] */
#define DEFAULT_GREEN_NS_STEPS 5
#define DEFAULT_GREEN_EW_STEPS 5
#define DEFAULT_YELLOW_STEPS   1

/* Domyslny limit krokow symulacji [kroki] */
#define DEFAULT_MAX_STEPS 50

/* Domyslne prawdopodobienstwo pojawienia sie auta w trybie losowym [%] */
#define DEFAULT_SPAWN_PROB 30

/* Domyslne ziarno generatora liczb losowych (0 = losowe) [ziarno] */
#define DEFAULT_SEED 67

/* ZAKRESY WALIDACJI */

/* Dozwolona liczba pasow na jednym wlocie [pasy] */
#define MIN_LANES_PER_APPROACH 1
#define MAX_LANES_PER_APPROACH 10

/* Dozwolone czasy trwania faz sygnalizacji [kroki] */
#define MIN_GREEN_STEPS  1
#define MIN_YELLOW_STEPS 0
#define MAX_LIGHT_STEPS  100

/* Dozwolona liczba krokow symulacji [kroki] */
#define MIN_SIM_STEPS 1
#define MAX_SIM_STEPS 10000

/* Dozwolony zakres prawdopodobienstwa generowania aut [%] */
#define PROB_MIN 0
#define PROB_MAX 100

/* Dozwolony zakres ziarna generatora liczb losowych [ziarno] */
#define MIN_SEED 0
#define MAX_SEED 10000

/* OBSLUGA PLIKOW SCENARIUSZA I BUFORY */

/* Poczatkowa pojemnosc tablicy zdarzen scenariusza [szt.] */
#define INITIAL_SCENARIO_CAPACITY 16

/* Maksymalna dlugosc linii w pliku scenariusza [znaki] */
#define MAX_LINE_LENGTH 128

/* Maksymalna dlugosc sciezki do pliku [znaki] */
#define MAX_PATH_LENGTH 256

/* Rozmiary buforow wejscia, komunikatow i etykiety pojazdu [znaki] */
#define INPUT_BUF_SIZE    64
#define ERR_BUF_SIZE      128
#define CAR_LENGTH_BUFFER 32

/* INTERFEJS */

/* Numery par kolorow dla init_pair() [indeks] */
#define PAIR_DEFAULT 1
#define PAIR_GREEN   2
#define PAIR_YELLOW  3
#define PAIR_RED     4
#define PAIR_HEADER  5

/* Opoznienie kroku w trybie automatycznym oraz tryb blokujacy [ms] */
#define AUTO_STEP_DELAY_MS     500
#define BLOCKING_INPUT_TIMEOUT (-1)

/* Maksymalna liczba aut rysowanych w jednej kolejce [pojazdy] */
#define MAX_VISIBLE_CARS 10

/* Maksymalna szerokosc pojedynczego pojazdu w konsoli [znaki] */
#define MAX_CAR_SLOT_WIDTH 10

/* Wymiary okien w widoku symulacji [wiersze / znaki] */
#define MAP_WIN_HEIGHT  (MAX_VISIBLE_CARS * 2 + 7)
#define MAP_WIN_WIDTH   (MAX_VISIBLE_CARS * MAX_CAR_SLOT_WIDTH + 7)
#define INFO_WIN_HEIGHT 20
#define INFO_WIN_WIDTH  30

/* Odstep poziomy miedzy sasiednimi pasami na wlotach N/S [znaki] */
#define LANE_SPACING_X 7

/* Odstep poczatku kolejek od srodka skrzyzowania [wiersze / znaki] */
#define CENTER_OFFSET_Y 3
#define CENTER_OFFSET_X 16

/* TYPY KONFIGURACYJNE */

/* Kierunki wlotow (kolejnosc indeksow w tablicach) */
typedef enum {
    DIR_NORTH = 0,
    DIR_SOUTH = 1,
    DIR_EAST = 2,
    DIR_WEST = 3
} Direction;

/* Fazy sygnalizacji swietlnej */
typedef enum {
    PHASE_NS_GREEN = 0,  /* Zielone dla N-S */
    PHASE_NS_YELLOW = 1, /* Zolte po N-S */
    PHASE_EW_GREEN = 2,  /* Zielone dla E-W */
    PHASE_EW_YELLOW = 3  /* Zolte po E-W */
} TrafficPhase;

/* Konfiguracja symulacji */
typedef struct {
    int green_ns_duration;              /* Czas zielonego dla N-S [kroki] */
    int green_ew_duration;              /* Czas zielonego dla E-W [kroki] */
    int yellow_duration;                /* Czas zoltego [kroki] */
    int max_steps;                      /* Limit krokow symulacji [kroki] */
    int lanes_count[DIRECTION_COUNT];   /* Liczba pasow na kazdym wlocie [pasy] */
    bool use_random_traffic;            /* Tryb ruchu: true = losowy, false = scenariusz */
    int spawn_prob[DIRECTION_COUNT];    /* Prawdopodobienstwo pojawienia sie auta [%] */
    unsigned int random_seed;           /* Ziarno generatora (0 = z zegara) [ziarno] */
} SimConfig;

#endif 