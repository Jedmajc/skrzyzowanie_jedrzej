#ifndef CONFIG_H
#define CONFIG_H

/* Liczba wlotow skrzyzowania [szt.] */
#define DIRECTION_COUNT 4

/* Maksymalna liczba pasow na jednym wlocie [pasy] - przygotowane pod pkt (e) */
#define MAX_LANES_PER_APPROACH 10

/* Domyslna liczba pasow na wlocie w wersji podstawowej [pasy] */
#define DEFAULT_LANES_PER_APPROACH 1

/* Domyslny czas trwania fazy zielonej N-S [kroki] */
#define DEFAULT_GREEN_NS_STEPS 5

/* Domyslny czas trwania fazy zielonej E-W [kroki] */
#define DEFAULT_GREEN_EW_STEPS 5

/* Domyslny czas trwania fazy zoltej / przejsciowej [kroki] (0 jesli brak) */
#define DEFAULT_YELLOW_STEPS 1

/* Maksymalna liczba krokow symulacji [kroki] */
#define DEFAULT_MAX_STEPS 50

/* Maksymalna dlugosc linii w pliku scenariusza [znaki] */
#define MAX_LINE_LENGTH 128

/* Maksymalna dlugosc sciezki do pliku [znaki] */
#define MAX_PATH_LENGTH 256

/* Bufor dla dynamicznego wyseitlania aut */
#define CAR_LENGTH_BUFFOR 32

/* Domyslne prawdopodobienstwo pojawienia sie auta */
#define DEFAULT_SPAWN_PROB 30

/* Domyslne ziarno */
#define DEFAULT_SEED 67420692137

/* Maksymalne prawdopodobienstwo utworzenia samochodu */
#define PROB_MAX 100

/* Kierunki wlotow (kolejnosc indeksow w tablicach) */
typedef enum {
    DIR_NORTH = 0,
    DIR_SOUTH = 1,
    DIR_EAST = 2,
    DIR_WEST = 3
} Direction;

/* Fazy sygnalizacji swietlnej */
typedef enum {
    PHASE_NS_GREEN = 0, /* Ruch Polnoc-Poludnie */
    PHASE_NS_YELLOW = 1, /* Zmiana po N-S */
    PHASE_EW_GREEN = 2, /* Ruch Wschod-Zachod */
    PHASE_EW_YELLOW = 3  /* Zmiana po E-W */
} TrafficPhase;

/* Konfiguracja symulacji - latwa do modyfikacji z menu */
typedef struct {
    int green_ns_duration;              /* Czas zielonego dla N-S [kroki] */
    int green_ew_duration;              /* Czas zielonego dla E-W [kroki] */
    int yellow_duration;                /* Czas zoltego [kroki] */
    int max_steps;                      /* Limit krokow symulacji [kroki] */
    int lanes_count[DIRECTION_COUNT];   /* Liczba pasow na kazdym wlocie [pasy] */
    bool use_random_traffic;
    int spawn_prob[DIRECTION_COUNT];
    unsigned int random_seed;
} SimConfig;

#endif /* CONFIG_H */