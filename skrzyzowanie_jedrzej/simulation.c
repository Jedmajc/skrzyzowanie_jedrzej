#include <stddef.h>
#include "simulation.h"
#include "queue.h"
#include "scenario.h"
#include <stdlib.h>
#include <time.h>
#include <stdio.h>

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

static void sim_free_approaches(Simulation* sim) {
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

void sim_cleanup(Simulation* sim) {
	scenario_free(&sim->scenario);
	sim_free_approaches(sim);
}

void sim_reset_state(Simulation* sim) {
	if (sim->config.random_seed == 0) {
		sim->active_seed = (unsigned int)time(NULL);
	}
	else {
		sim->active_seed = sim->config.random_seed;
	}
	srand(sim->active_seed);

	sim->current_step = 0;
	sim->next_vehicle_id = 1;
	sim->is_running = false;
	sim->stats.total_served = 0;
	sim->stats.total_spawned = 0;
	sim->stats.total_wait_time = 0;
	sim->lights.current_phase = PHASE_NS_GREEN;
	sim->lights.steps_in_current_phase = 0;

	sim_free_approaches(sim);

	for (int d = 0; d < DIRECTION_COUNT; d++) {
		sim->stats.max_queue_len[d] = 0;
		sim->stats.served_per_dir[d] = 0;

		Approach* appr = &sim->approaches[d];
		appr->dir = (Direction)d;
		appr->lane_count = sim->config.lanes_count[d];
		appr->lanes = malloc(appr->lane_count * sizeof(Lane));
		if (appr->lanes == NULL) {
			appr->lane_count = 0;
		}
		for (int l = 0;l < appr->lane_count;l++) {
			queue_init(&appr->lanes[l].queue);
		}
	}
}

bool sim_save_state(const Simulation* sim, const char* filepath) {
	FILE* f = fopen(filepath, "w");
	if (f == NULL) {
		return false;
	}

	/* 1. Zapis konfiguracji */
	fprintf(f, "%d %d %d %d %d %u\n",
		sim->config.green_ns_duration,
		sim->config.green_ew_duration,
		sim->config.yellow_duration,
		sim->config.max_steps,
		sim->config.use_random_traffic ? 1 : 0,
		sim->config.random_seed
	);

	for (int d = 0; d < DIRECTION_COUNT; d++) {
		fprintf(f, "%d %d\n", 
			sim->config.lanes_count[d],
			sim->config.spawn_prob[d]);
	}

	/* 2. Zapis stanu symulacji i swiatel */
	fprintf(f, "%d %d %d %d %u\n", 
		sim->current_step,
		sim->next_vehicle_id,
		(int)sim->lights.current_phase,
		sim->lights.steps_in_current_phase,
		sim->active_seed);

	/* 3. Zapis statystyk */
	fprintf(f, "%d %d %d\n",
		sim->stats.total_served,
		sim->stats.total_spawned,
		sim->stats.total_wait_time);

	for (int d = 0; d < DIRECTION_COUNT; d++) {
		fprintf(f, "%d %d\n",
			sim->stats.max_queue_len[d],
			sim->stats.served_per_dir[d]);
	}

	/* 4. Zapis kolejek pojazdow */
	for (int d = 0; d < DIRECTION_COUNT; d++) {
		const Approach* appr = &sim->approaches[d];
		for (int l = 0; l < appr->lane_count; l++) {
			const VehicleQueue* q = &appr->lanes[l].queue;
			fprintf(f, "%d\n", q->count);

			const QueueNode* node = q->head;
			while (node != NULL) {
				fprintf(f, "%d %d\n",
					node->vehicle.id,
					node->vehicle.arrival_step);
				node = node->next;
			}
		}
	}
	fclose(f);
	return true;
}

bool sim_load_state(Simulation* sim, const char* filepath) {
	FILE* f = fopen(filepath, "r");
	if (f == NULL) {
		return false;
	}

	int use_rand_int = 0;

	/* 1. Wczytanie konfiguracji */
	if (fscanf(f, "%d %d %d %d %d %u",
		&sim->config.green_ns_duration,
		&sim->config.green_ew_duration,
		&sim->config.yellow_duration,
		&sim->config.max_steps,
		&use_rand_int,
		&sim->config.random_seed) != 6) {
		fclose(f);
		return false;
	}
	sim->config.use_random_traffic = (use_rand_int != 0);

	for (int d = 0; d < DIRECTION_COUNT; d++) {
		if (fscanf(f, "%d %d", &sim->config.lanes_count[d], &sim->config.spawn_prob[d]) != 2 || /* 2 - oczekiwana ilosc argumentow */
			sim->config.lanes_count[d] < MIN_LANES_PER_APPROACH || sim->config.lanes_count[d] > MAX_LANES_PER_APPROACH) {
			fclose(f);
			return false;
		}
	}

	sim_reset_state(sim);

	/* 2. Wczytanie stanu symulacji i swiatel */
	int phase_int = 0;
	if (fscanf(f, "%d %d %d %d %u",
		&sim->current_step,
		&sim->next_vehicle_id,
		&phase_int,
		&sim->lights.steps_in_current_phase,
		&sim->active_seed) != 5 || /* 5 - oczekiwana ilosc argumentow */
		phase_int < PHASE_NS_GREEN || phase_int > PHASE_EW_YELLOW) {
		fclose(f);
		return false;
	}

	srand(sim->active_seed);
	sim->lights.current_phase = (TrafficPhase)phase_int;

	/* 3. Wczytanie statystyk */
	if (fscanf(f, "%d %d %d",
		&sim->stats.total_served,
		&sim->stats.total_spawned,
		&sim->stats.total_wait_time) != 3) { /* 3 - oczekiwana ilosc argumentow */
		fclose(f);
		return false;
	}

	for (int d = 0; d < DIRECTION_COUNT; d++) {
		if (fscanf(f, "%d %d", &sim->stats.max_queue_len[d], &sim->stats.served_per_dir[d]) != 2) { /* 2 - oczekiwana ilosc argumentow */
			fclose(f);
			return false;
		}
	}

	/* 4. Wczytanie kolejek pojazdow */
	for (int d = 0; d < DIRECTION_COUNT; d++) {
		Approach* appr = &sim->approaches[d];
		for (int l = 0; l < appr->lane_count; l++) {
			int q_count = 0;
			if (fscanf(f, "%d", &q_count) != 1 || q_count < 0) { /* 1 - oczekiwana ilosc argumentow */
				fclose(f);
				return false;
			}
			for (int i = 0; i < q_count; i++) {
				Vehicle v;
				if (fscanf(f, "%d %d", &v.id, &v.arrival_step) != 2) {
					fclose(f);
					return false;
				}
				if (!queue_enqueue(&appr->lanes[l].queue, v)) {
					fclose(f);
					return false;
				}
			}
		}
	}

	fclose(f);
	return true;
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


bool sim_can_direction_pass(const TrafficLights* lights, Direction dir) {
	if (lights->current_phase == PHASE_NS_GREEN && dir == DIR_NORTH || lights->current_phase == PHASE_NS_GREEN && dir == DIR_SOUTH) {
		return true;
	}
	else if ((lights->current_phase == PHASE_EW_GREEN && dir == DIR_EAST) || (lights->current_phase == PHASE_EW_GREEN && dir == DIR_WEST)) {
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

static void sim_spawn_vehicle(Simulation* sim, Direction dir) {
	if (sim->approaches[dir].lane_count == 0) { 
		return; 
	}
	Vehicle v = { sim->next_vehicle_id, sim->current_step };
	sim->next_vehicle_id++;

	int lane_i = sim_find_shortest_lane(&sim->approaches[dir]);
	if (queue_enqueue(&sim->approaches[dir].lanes[lane_i].queue, v)) {
		sim->stats.total_spawned++;
	}
}

static void sim_spawn_from_scenario(Simulation* sim) {
	for (int i = 0; i < sim->scenario.count; i++) {
		ScenarioEvent ev = sim->scenario.events[i];

		if (ev.step == sim->current_step) {
			sim_spawn_vehicle(sim, ev.dir);
		}
	}
}

static void sim_spawn_random(Simulation* sim) {
	for (int d = 0; d < DIRECTION_COUNT; d++) {
		if (rand() % PROB_MAX < sim->config.spawn_prob[d]) {
			sim_spawn_vehicle(sim, (Direction)d);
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
	if (sim->config.use_random_traffic) {
		sim_spawn_random(sim);
	}
	else {
		sim_spawn_from_scenario(sim);
	}
	sim_process_traffic(sim);
	sim_update_max_queues(sim);
	sim_update_lights(sim);
	sim->current_step++;
}

bool sim_is_finished(const Simulation* sim) {
	if (sim->current_step >= sim->config.max_steps) {
		return true;
	}
	return false;
}