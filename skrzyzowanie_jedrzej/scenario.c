#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scenario.h"

void scenario_init(Scenario* sc) {
    /* TODO: Ustaw events = NULL, count = 0, capacity = 0, is_loaded = false */
}

void scenario_free(Scenario* sc) {
    /* TODO: Wywolaj free(sc->events) i zresetuj pola przez scenario_init(sc) */
}

bool parse_direction_char(char c, Direction* out_dir) {
    /* TODO: Zamien 'N'/'n' -> DIR_NORTH itd. Dla innego znaku zwroc false */
    return false;
}

/* Funkcja pomocnicza (static) do dodania zdarzenia z powiekszaniem tablicy przez realloc */
static bool scenario_append_event(Scenario* sc, ScenarioEvent ev) {
    /* TODO:
     * Jesli sc->count == sc->capacity:
     *   Oblicz new_cap = (sc->capacity == 0) ? 16 : sc->capacity * 2;
     *   Uzyj tymczasowego wskaznika przy realloc! Jesli zwroci NULL -> zwroc false.
     * Dodaj ev na koniec tablicy i zwieksz sc->count.
     */
    return false;
}

bool scenario_load_from_file(Scenario* sc, const char* filepath, char* err_buf, size_t err_size) {
    /* TODO:
     * 1. Otworz plik: FILE* f = fopen(filepath, "r"); sprawdz czy f != NULL.
     * 2. Wyczysc stary scenariusz (scenario_free).
     * 3. Czytaj plik linia po linii petla: while (fgets(line, sizeof(line), f) != NULL).
     *    - Zliczaj numer linii (do czytelnych komunikatow bledow!).
     *    - Ignoruj puste linie i komentarze (np. pierwszy znak '#' lub '\n').
     *    - Uzyj sscanf(line, "%d %c %c", &step, &dir_char, &extra) == 2
     *      (trzeci %c wykrywa smieci na koncu linii!).
     *    - Zwaliduj: step >= 0 oraz parse_direction_char(dir_char, &dir).
     *    - W razie bledu wypisz dokladny numer linii, zamknij plik, zwolnij pamiec i zwroc false.
     *    - Dodaj zdarzenie przez scenario_append_event.
     * 4. Zamknij plik (fclose), ustaw sc->is_loaded = true i zwroc true.
     */
    return false;
}