#include "types.h"
#include "simulation.h"
#include "ui.h"

int main(void) {
    Simulation sim;

    sim_init(&sim);
    if (ui_init()) {
        ui_run_menu(&sim);
        ui_cleanup();
    }
    sim_cleanup(&sim);

    return 0;
}