#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "scenario.h"

void scenario_init(Scenario* sc) {
	sc->events = NULL;
	sc->count = 0;
	sc->capacity = 0;
	sc->is_loaded = false;

}

void scenario_free(Scenario* sc) {
	free(sc->events);
	scenario_init(sc);
}

bool parse_direction_char(char c, Direction* out_dir) {

	if (out_dir == NULL) {
		return false;
	}

	switch (c) {
	case 'N':
	case 'n':
		*out_dir = DIR_NORTH;
		return true;
	case 'S':
	case 's':
		*out_dir = DIR_SOUTH;
		return true;
	case 'E':
	case 'e':
		*out_dir = DIR_EAST;
		return true;
	case 'W':
	case 'w':
		*out_dir = DIR_WEST;
		return true;
	default:
		return false;
	}

    return false;
}

/* Funkcja pomocnicza (static) do dodania zdarzenia z powiekszaniem tablicy przez realloc */
static bool scenario_append_event(Scenario* sc, ScenarioEvent ev) {
	int new_cap = INITIAL_SCENARIO_CAPACITY;
    
	if (sc->count == sc->capacity) {
		if (sc->capacity == 0) {
			new_cap = INITIAL_SCENARIO_CAPACITY;
		}
		else {
			new_cap = sc->capacity * 2;
		}

	}
	ScenarioEvent* temp = realloc(sc->events, new_cap * sizeof(ScenarioEvent));

	if (temp == NULL) {
		return false;
	}

	sc->events = temp;
	sc->capacity = new_cap;

	sc->events[sc->count] = ev;
	sc->count++;

	return true;

    return false;
}

bool scenario_load_from_file(Scenario* sc, const char* filepath, char* err_buf, size_t err_size) {

	int step;
	char dir_char, trash;
	Direction dir;

	FILE* f = fopen(filepath, "r");
	if (f == NULL) {
		snprintf(err_buf, err_size, "Nie udalo sie otworzyc pliku");
		return false;
	}
	scenario_free(sc);
	char line[MAX_LINE_LENGTH];
	int line_num = 0;

	while (fgets(line, sizeof(line), f) != NULL) {
		line_num++;
		if (line[0] == '\n' || line[0] == '\r' || line[0] == '#') {
			continue;
		}

		int result = sscanf(line, "%d %c %c", &step, &dir_char, &trash);

		if (result != 2) {
			snprintf(err_buf, err_size, "Nie odpowiednia liczba argumentow (wymagane: 2) w lini: %d", line_num);
			fclose(f);
			scenario_free(sc);
			return false;
		}
		if (step < 0) {
			snprintf(err_buf, err_size, "Krok pojawienia sie samochodu nie moze byc mniejszy od 0. Blad w lini: %d", line_num);
			fclose(f);
			scenario_free(sc);
			return false;
		}
		if (!parse_direction_char(dir_char, &dir)) {
			snprintf(err_buf, err_size, "Nie poprawny znak kierunku. Blad w lini: %d", line_num);
			fclose(f);
			scenario_free(sc);
			return false;
		}

		ScenarioEvent ev = { step, dir };
		if (!scenario_append_event(sc, ev)) {
			snprintf(err_buf, err_size, "Blad wczytywania scenariusza: brak papmieci");
			fclose(f);
			scenario_free(sc);
			return false;
		}

	}

	fclose(f);
	sc->is_loaded = true;

    return true;
}