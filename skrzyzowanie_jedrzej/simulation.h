#ifndef SIMULATION_H
#define SIMULATION_H

#include <stdbool.h>
#include "types.h"

void config_set_defaults(SimConfig* cfg);
void sim_init(Simulation* sim);
void sim_reset_state(Simulation* sim);
void sim_cleanup(Simulation* sim);

void sim_step(Simulation* sim);
bool sim_is_finished(const Simulation* sim);
bool sim_can_direction_pass(const TrafficLights* lights, Direction dir);
bool sim_save_state(const Simulation* sim, const char* filepath);
bool sim_load_state(Simulation* sim, const char* filepath);

#endif 
