#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include "types.h"

/* Inicjalizacja trybu curses (wywolac raz na poczatku main) */
bool ui_init(void);

/* Zamkniecie trybu curses i przywrocenie terminala (wywolac przed koncem main) */
void ui_cleanup(void);

/* Glowna petla menu tekstowego */
void ui_run_menu(Simulation* sim);

/* Rysowanie aktualnego stanu skrzyzowania */
void ui_print_intersection_state(const Simulation* sim);

/* Ekran podsumowania po zakonczeniu symulacji */
void ui_print_summary(const Simulation* sim);

#endif /* UI_H */