#include <stddef.h>
#include "simulation.h"
#include "queue.h"
#include "scenario.h"

void config_set_defaults(SimConfig* cfg) {
    /* TODO: Ustaw domyslne stale z config.h dla czasow swiatel, max_steps i lanes_count */
}

void sim_init(Simulation* sim) {
    /* TODO:
     * 1. config_set_defaults(&sim->config);
     * 2. scenario_init(&sim->scenario);
     * 3. sim_reset_state(sim);
     */
}

void sim_reset_state(Simulation* sim) {
    /* TODO:
     * Resetuje stan przed nowym uruchomieniem (BEZ kasowania konfiguracji i scenariusza!):
     * - current_step = 0, next_vehicle_id = 1, is_running = false
     * - wyzeruj statystyki (stats)
     * - ustaw lights na PHASE_NS_GREEN i steps_in_current_phase = 0
     * - dla kazdego wlotu (0..DIRECTION_COUNT-1) ustaw dir, lane_count z configu
     *   oraz wywolaj queue_init dla kazdego pasa.
     */
}

void sim_cleanup(Simulation* sim) {
    /* TODO: Zwolnij pamiec dynamiczna (scenario_free) */
}

bool sim_can_direction_pass(const TrafficLights* lights, Direction dir) {
    /* TODO:
     * Zwroc true jesli:
     * - (current_phase == PHASE_NS_GREEN) i dir to NORTH lub SOUTH
     * - (current_phase == PHASE_EW_GREEN) i dir to EAST lub WEST
     * W przeciwnym razie (zolte lub czerwone) zwroc false.
     */
    return false;
}

/* Funkcje pomocnicze (static) - zgodnie z wytyczna o krotkich funkcjach */
static void sim_spawn_from_scenario(Simulation* sim) {
    /* TODO:
     * Przejdz po sim->scenario.events.
     * Jesli event.step == sim->current_step:
     *   - Stworz nowy Vehicle { id = sim->next_vehicle_id++, arrival_step = sim->current_step }.
     *   - Wybierz pas (na razie pas nr 0, pozniej najkrotsza kolejke!).
     *   - Wywolaj queue_enqueue. Jesli sukces -> stats.total_spawned++, jesli pelna -> stats.dropped_vehicles++.
     */
}

static void sim_process_traffic(Simulation* sim) {
    /* TODO:
     * Dla kazdego wlotu (d = 0..DIRECTION_COUNT-1):
     *   Jesli sim_can_direction_pass(&sim->lights, (Direction)d):
     *     Dla kazdego aktywnego pasa na tym wlocie:
     *       Jesli queue_dequeue(&lane->queue, &served_car) zwrocilo true:
     *         sim->stats.total_served++;
     */
}

static void sim_update_lights(Simulation* sim) {
    /* TODO:
     * 1. Zwieksz sim->lights.steps_in_current_phase.
     * 2. Sprawdz limit czasu dla biezacej fazy z sim->config.
     * 3. Jesli limit osiagniety: przejdz do kolejnej fazy (cykl: NS_GREEN -> NS_YELLOW -> EW_GREEN -> EW_YELLOW -> NS_GREEN)
     *    i wyzeruj steps_in_current_phase.
     *    Wskazowka: jesli yellow_duration == 0, od razu przeskakuj fazy zolte!
     */
}

void sim_step(Simulation* sim) {
    /* Kolejnosc w jednym kroku czasowym: */
    sim_spawn_from_scenario(sim);
    sim_process_traffic(sim);
    sim_update_lights(sim);
    sim->current_step++;
}

bool sim_is_finished(const Simulation* sim) {
    /* TODO: Zwroc true, jesli sim->current_step >= sim->config.max_steps */
    return true;
}