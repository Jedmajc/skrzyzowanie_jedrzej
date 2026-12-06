#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include "types.h"

bool ui_init(void);

void ui_cleanup(void);

void ui_run_menu(Simulation* sim);

void ui_print_intersection_state(const Simulation* sim);

void ui_print_summary(const Simulation* sim);

#endif 