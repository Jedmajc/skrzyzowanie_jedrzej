#include <stddef.h>
#include "simulation.h"
#include "queue.h"
#include "scenario.h"
#include <stdlib.h>

void config_set_defaults(SimConfig* cfg) {
	cfg->green_ew_duration = DEFAULT_GREEN_EW_STEPS;
	cfg->green_ns_duration = DEFAULT_GREEN_NS_STEPS;
	cfg->yellow_duration = DEFAULT_YELLOW_STEPS;
	cfg->max_steps = DEFAULT_MAX_STEPS;
	cfg->random_seed = DEFAULT_SEED;
	cfg->use_random_traffic = false;

	for (int d = 0; d < DIRECTION_COUNT; d++) {
		cfg->lanes_count[d] = DEFAULT_LANES_PER_APPROACH;
		cfg->spawn_prob[d] = DEFAULT_SPAWN_PROB;
	}
}

void sim_reset_state(Simulation* sim) {
	sim->current_step = 0;
	sim->next_vehicle_id = 1;
	sim->is_running = false;
	sim->stats.total_served = 0;
	sim->stats.total_spawned = 0;
	sim->stats.total_wait_time = 0;
	sim->lights.current_phase = PHASE_NS_GREEN;
	sim->lights.steps_in_current_phase = 0;

	for (int d = 0; d < DIRECTION_COUNT; d++) {
		sim->stats.max_queue_len[d] = 0;
		sim->stats.served_per_dir[d] = 0;
		Approach* appr = &sim->approaches[d];
		for (int l = 0;l < appr->lane_count;l++) {
			queue_clear(&appr->lanes[l].queue);
		}
		free(appr->lanes);
		appr->dir = (Direction)d;
		appr->lane_count = sim->config.lanes_count[d];
		appr->lanes = malloc(appr->lane_count * sizeof(Lane));
		for (int l = 0;l < appr->lane_count;l++) {
			if (appr->lanes != NULL) {
				queue_init(&appr->lanes[l].queue);
			}
		}
	}
}

void sim_init(Simulation* sim) {
	config_set_defaults(&sim->config);
	for (int d = 0; d < DIRECTION_COUNT; d++) {
		Approach* appr = &sim->approaches[d];
		appr->lanes = NULL;
		appr->lane_count = 0;
	}

	sim_reset_state(sim);
	scenario_init(&sim->scenario);

}

void sim_cleanup(Simulation* sim) {
	scenario_free(&sim->scenario);
	for (int d = 0; d < DIRECTION_COUNT; d++) {
		Approach* appr = &sim->approaches[d];
		for (int a = 0; a < appr->lane_count; a++) {
			queue_clear(&appr->lanes[a].queue);
		}
		free(appr->lanes);
		appr->lanes = NULL;
		appr->lane_count = 0;
	}
}

bool sim_can_direction_pass(const TrafficLights* lights, Direction dir) {
	if (lights->current_phase == PHASE_NS_GREEN && dir == DIR_NORTH || lights->current_phase == PHASE_NS_GREEN && dir == DIR_SOUTH) {
		return true;
	}
	else if (lights->current_phase == PHASE_EW_GREEN && dir == DIR_EAST || lights->current_phase == PHASE_EW_GREEN && dir == DIR_WEST) {
		return true;
	}
	else {
		return false;
	}
}

static int sim_find_shortest_lane(const Approach* appr) {
	int shortest_l = appr->lanes->queue.count;
	int lane_i = 0;
	for (int l = 1; l < appr->lane_count; l++) {
		if (appr->lanes[l].queue.count < shortest_l) {
			shortest_l = appr->lanes[l].queue.count;
			lane_i = l;
		}
	}

	return lane_i;
}

static void sim_update_max_queues(Simulation* sim) {
	for (int d = 0; d < DIRECTION_COUNT; d++) {
		int current_len = 0;
		for (int l = 0; l < sim->approaches[d].lane_count; l++) {
			current_len += sim->approaches[d].lanes[l].queue.count;
		}
		if (current_len > sim->stats.max_queue_len[d]) {
			sim->stats.max_queue_len[d] = current_len;
		}
	}
}

/* Funkcje pomocnicze (static) - zgodnie z wytyczna o krotkich funkcjach */
static void sim_spawn_from_scenario(Simulation* sim) {
	for (int i = 0; i < sim->scenario.count; i++) {
		ScenarioEvent ev = sim->scenario.events[i];

		if (ev.step == sim->current_step) {
			Vehicle v = { sim->next_vehicle_id, sim->current_step };
			sim->next_vehicle_id++;
			
			if (queue_enqueue(&sim->approaches[ev.dir].lanes[sim_find_shortest_lane(&sim->approaches[ev.dir])].queue, v)) {
				sim->stats.total_spawned++;
			}
		}
	}
}

static void sim_process_traffic(Simulation* sim) {
	Vehicle v;
	for (int d = 0; d < DIRECTION_COUNT; d++) {
		Approach* appr = &sim->approaches[d];
		if (sim_can_direction_pass(&sim->lights, (Direction)d)) {
			for (int l = 0; l < appr->lane_count; l++) {
				if (queue_dequeue(&appr->lanes[l].queue, &v)) {
					sim->stats.total_served++;
					sim->stats.served_per_dir[d]++;
					sim->stats.total_wait_time += sim->current_step - v.arrival_step;
				}
			}
		}
	}
}

static void sim_update_lights(Simulation* sim) {
	sim->lights.steps_in_current_phase++;
	switch (sim->lights.current_phase) {
	case PHASE_NS_GREEN:
		if (sim->lights.steps_in_current_phase >= sim->config.green_ns_duration) {
			if (sim->config.yellow_duration != 0) {
				sim->lights.current_phase = PHASE_NS_YELLOW;
			}
			else {
				sim->lights.current_phase = PHASE_EW_GREEN;
			}
			sim->lights.steps_in_current_phase = 0;
			
		}
		break;

	case PHASE_EW_GREEN:
		if (sim->lights.steps_in_current_phase >= sim->config.green_ew_duration) {
			if (sim->config.yellow_duration != 0) {
				sim->lights.current_phase = PHASE_EW_YELLOW;
			}
			else {
				sim->lights.current_phase = PHASE_NS_GREEN;
			}
			sim->lights.steps_in_current_phase = 0;
			
		}
		break;

	case PHASE_EW_YELLOW:
		if (sim->lights.steps_in_current_phase >= sim->config.yellow_duration) {
			sim->lights.current_phase = PHASE_NS_GREEN;
			sim->lights.steps_in_current_phase = 0;
			
		}
		break;

	case PHASE_NS_YELLOW:
		if (sim->lights.steps_in_current_phase >= sim->config.yellow_duration) {
			sim->lights.current_phase = PHASE_EW_GREEN;
			sim->lights.steps_in_current_phase = 0;
			
		}
		break;
	}



}

void sim_step(Simulation* sim) {
	sim_spawn_from_scenario(sim);
	sim_process_traffic(sim);
	sim_update_max_queues(sim);
	sim_update_lights(sim);
	sim->current_step++;
}

bool sim_is_finished(const Simulation* sim) {
	/* TODO: Zwroc true, jesli sim->current_step >= sim->config.max_steps */
	if (sim->current_step >= sim->config.max_steps) {
		return true;
	}
	return false;
}