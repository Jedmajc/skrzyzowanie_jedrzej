#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>
#include "config.h"

/* Reprezentacja pojedynczego pojazdu */
typedef struct {
    int id;             /* Unikalny identyfikator pojazdu */
    int arrival_step;   /* Krok symulacji, w ktorym pojazd sie pojawil */
} Vehicle;

typedef struct QueueNode  {
    Vehicle vehicle;
    struct QueueNode* next;
} QueueNode;

typedef struct {
    QueueNode* head;   /* Wskaznik pierwszego pojazdu do obsluzenia */
    QueueNode* tail;   /* Wskaznik miejsca dla nowego pojazdu */
    int count;  /* Aktualna liczba pojazdow w kolejce */
} VehicleQueue;

/* Pojedynczy pas ruchu */
typedef struct {
    VehicleQueue queue;
} Lane;

/* Wlot skrzyzowania */
typedef struct {
    Direction dir;
    int lane_count;
    Lane* lanes;
} Approach;

/* Stan sygnalizacji swietlnej */
typedef struct {
    TrafficPhase current_phase;
    int steps_in_current_phase; /* Ile krokow trwa juz obecna faza */
} TrafficLights;

/* Pojedyncze zdarzenie ze scenariusza */
typedef struct {
    int step;       /* Krok pojawienia sie pojazdu */
    Direction dir;  /* Wlot, na ktorym pojawia sie pojazd */
} ScenarioEvent;

/* Wczytany scenariusz */
typedef struct {
    ScenarioEvent* events;
    int count;      /* Liczba wczytanych zdarzen */
    int capacity;   /* Zaalokowany rozmiar tablicy */
    bool is_loaded;
} Scenario;

/* Statystyki symulacji */
typedef struct {
    int total_served;                   /* Laczna liczba obsluzonych pojazdow */
    int total_spawned;                  /* Laczna liczba wygenerowanych pojazdow */
    int max_queue_len[DIRECTION_COUNT]; /* Maksymalan dlugosc kolejki dla danego wlotu */
    int total_wait_time;                /* Ile czasu wszystkie auta w sumie czekaly w kolejce */
    int served_per_dir[DIRECTION_COUNT]; /* Ile aut obsluzone dla danego kierunku */
} SimStats;

/* Glowna struktura spinajaca cala symulacje */
typedef struct {
    SimConfig config;
    Approach approaches[DIRECTION_COUNT];
    TrafficLights lights;
    Scenario scenario;
    SimStats stats;
    int current_step;       /* Aktualny krok symulacji */
    int next_vehicle_id;    /* Licznik do nadawania unikalnych ID */
    bool is_running;
    unsigned int active_seed; 
} Simulation;

#endif