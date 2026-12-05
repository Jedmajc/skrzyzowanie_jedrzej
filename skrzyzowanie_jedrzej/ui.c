#include <curses.h>
#include <stdio.h>
#include <string.h>
#include "ui.h"
#include "simulation.h"
#include "scenario.h"

/* Numery par kolorow dla init_pair() [indeks] */
#define PAIR_DEFAULT 1
#define PAIR_GREEN   2
#define PAIR_YELLOW  3
#define PAIR_RED     4
#define PAIR_HEADER  5

/* Minimalne wymiary terminala [znaki] */
#define MIN_TERM_ROWS 24
#define MIN_TERM_COLS 80

/* Rozmiary buforow wejscia i komunikatow [znaki] */
#define INPUT_BUF_SIZE 64
#define ERR_BUF_SIZE   128

/* Wymiary okien w widoku symulacji [znaki] */
#define MAP_WIN_HEIGHT 18
#define MAP_WIN_WIDTH  48
#define INFO_WIN_HEIGHT 18
#define INFO_WIN_WIDTH  30

bool ui_init(void) {

    if (initscr() == NULL) {
        return false;
    }
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);

    if (has_colors()) {
        start_color();
        init_pair(PAIR_DEFAULT, COLOR_WHITE, COLOR_BLACK);
        init_pair(PAIR_GREEN, COLOR_GREEN, COLOR_BLACK);
        init_pair(PAIR_YELLOW, COLOR_YELLOW, COLOR_BLACK);
        init_pair(PAIR_RED, COLOR_RED, COLOR_BLACK);
        init_pair(PAIR_HEADER, COLOR_BLUE, COLOR_BLACK);
    }

    return true;
}

void ui_cleanup(void) {
    endwin();
}

/* Funkcja pomocnicza: bezpieczne wczytanie napisu w trybie curses */
static void ui_read_string(int y, int x, const char* prompt, char* out_buf, int max_len) {
    mvprintw(y, x, "%s", prompt);
    echo();
    curs_set(1);
    refresh();
    getnstr(out_buf, max_len - 1);
    noecho();
    curs_set(0);
}

/* Funkcja pomocnicza: zwraca numer pary kolorow dla swiatla na danym kierunku */
static int ui_get_light_color_pair(const TrafficLights* lights, Direction dir) {

    if (dir == DIR_NORTH || dir == DIR_SOUTH) {
        switch (lights->current_phase) {
        case PHASE_NS_GREEN:
            return PAIR_GREEN;

        case PHASE_NS_YELLOW:
            return PAIR_YELLOW;

        case PHASE_EW_GREEN:
        case PHASE_EW_YELLOW:
            return PAIR_RED;
        }
    }

    if (dir == DIR_EAST || dir == DIR_WEST) {
        switch (lights->current_phase) {
        case PHASE_EW_GREEN:
            return PAIR_GREEN;

        case PHASE_EW_YELLOW:
            return PAIR_YELLOW;

        case PHASE_NS_GREEN:
        case PHASE_NS_YELLOW:
            return PAIR_RED;
        }
    }

    return PAIR_DEFAULT;
}

/* Funkcja pomocnicza: wczytanie liczby int z zakresu [min_val, max_val] */
static int ui_read_int(int y, int x, const char* prompt, int min_val, int max_val) {

    char buf[INPUT_BUF_SIZE];
    int val;
    char extra;

    while (1) {
        move(y, 0);
        clrtoeol();

        ui_read_string(y, x, prompt, buf, INPUT_BUF_SIZE);

        if (sscanf(buf, "%d %c", &val, &extra) == 1 && val >= min_val && val <= max_val) {
            move(y + 1, 0);
            clrtoeol();
            return val;
        }
        else {
            attron(COLOR_PAIR(PAIR_RED));
            mvprintw(y + 1, x, "Blad podczas wczytywania. Podaj liczbe z zakresu %d - %d", min_val, max_val);
            attroff(COLOR_PAIR(PAIR_RED));
            refresh();
        }
    }

    return min_val;
}

static int ui_count_approach_vehicles(const Approach* appr) {
    int sum = 0;
    for (int l = 0; l < appr->lane_count; l++) {
        sum += appr->lanes[l].queue.count;
    }
    return sum;
}

/* Funkcja pomocnicza: rysuje samo skrzyzowanie w lewym oknie */
static void ui_draw_map_window(WINDOW* win, const Simulation* sim) {
    werase(win);
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " SKRZYZOWANIE ");

    for (int y = 5; y <= 12; y++) {
        mvwprintw(win, y, 22, "|");
    }
    mvwprintw(win, 8, 12, "----------+----------");

    const int pos_y[DIRECTION_COUNT] = { 3, 14,  8,  8 };
    const int pos_x[DIRECTION_COUNT] = { 18, 18, 35,  2 };
    const char labels[DIRECTION_COUNT] = { 'N', 'S', 'E', 'W' };

    for (int d = 0; d < DIRECTION_COUNT; d++) {
        int color = ui_get_light_color_pair(&sim->lights, (Direction)d);
        int cars = ui_count_approach_vehicles(&sim->approaches[d]);

        wattron(win, COLOR_PAIR(color) | A_BOLD);
        mvwprintw(win, pos_y[d], pos_x[d], "%c: [%2d]", labels[d], cars);
        wattroff(win, COLOR_PAIR(color) | A_BOLD);
    }

    wrefresh(win);
}

/* Funkcja pomocnicza: rysuje panel informacyjny w prawym oknie */
static void ui_draw_info_window(WINDOW* win, const Simulation* sim) {
    const char dir_labels[DIRECTION_COUNT] = { 'N', 'S', 'E', 'W' };

    werase(win);
    box(win, 0, 0);
    mvwprintw(win, 1, 1, " INFORMACJE ");
    mvwprintw(win, 2, 1, "Krok: %d / %d", sim->current_step, sim->config.max_steps);
    mvwprintw(win, 3, 1, "Obsluzone:  %d", sim->stats.total_served);
    mvwprintw(win, 4, 1, "Oczekujace: ");

    for (int a = 0; a < DIRECTION_COUNT; a++) {
        mvwprintw(win, 5+a, 1, "%c: %d", dir_labels[a], ui_count_approach_vehicles(&sim->approaches[a]));
    }
    wrefresh(win);

}

void ui_print_intersection_state(const Simulation* sim) {
    WINDOW* map_win = newwin(MAP_WIN_HEIGHT, MAP_WIN_WIDTH, 1, 1);
    WINDOW* info_win = newwin(INFO_WIN_HEIGHT, INFO_WIN_WIDTH, 1, MAP_WIN_WIDTH + 2);

    mvprintw(MAP_WIN_HEIGHT + 2, 1, "[SPACJA/ENTER] Nastepny krok | [Q] Przerwij");

    refresh();

    ui_draw_map_window(map_win, sim);
    ui_draw_info_window(info_win, sim);

    delwin(map_win);
    delwin(info_win);
}

void ui_print_summary(const Simulation* sim) {
    const char dir_labels[DIRECTION_COUNT] = { 'N', 'S', 'E', 'W' };

    clear();
    attron(COLOR_PAIR(PAIR_HEADER));
    mvprintw(1, 1, " PODSUMOWANIE ");
    attroff(COLOR_PAIR(PAIR_HEADER));
    mvprintw(2, 1, "Wykonane kroki:  %d", sim->config.max_steps);
    mvprintw(3, 1, "Obsluzone:  %d", sim->stats.total_served);
    for (int a = 0; a < DIRECTION_COUNT; a++) {
        mvprintw(4 + a, 1, "%c: %d", dir_labels[a], ui_count_approach_vehicles(&sim->approaches[a]));
    }
    mvprintw(10, 1, "Wcisnij dowolny przycisk zeby wrocic do menu: ");
    refresh();
    getch();
}

static void ui_configure_params(Simulation* sim) {
    
    clear();
    attron(COLOR_PAIR(PAIR_HEADER));
    mvprintw(1, 2, " KONFIGURACJA SYMULACJI ");
    attroff(COLOR_PAIR(PAIR_HEADER));

    sim->config.green_ns_duration = ui_read_int(3, 2, "Czas zielonego swiatla dla kierunkow N/S (1-100)", 1, 100);
    sim->config.green_ew_duration = ui_read_int(5, 2, "Czas zielonego swiatla dla kierunkow E/W (1-100)", 1, 100);
    sim->config.yellow_duration = ui_read_int(7, 2, "Czas zoltego swiatla(1-100)", 1, 100);
    sim->config.max_steps = ui_read_int(9, 2, "Ile krokow w symulacji (1-10000)", 1, 10000);

    attron(COLOR_PAIR(PAIR_GREEN));
    mvprintw(12, 2, "Zapisano konfiguracje, nacisnij dowolny klawisz aby isc dalej");
    attroff(COLOR_PAIR(PAIR_GREEN));
    refresh();
    getch();

    
}

static void ui_load_scenario_menu(Simulation* sim) {
    clear();

    char path[MAX_PATH_LENGTH];
    char err_buf[ERR_BUF_SIZE];
    ui_read_string(2, 2, "Podaj sciezke do pliku ze scenariuszem: ", path, MAX_PATH_LENGTH);
    if (scenario_load_from_file(&sim->scenario, path)) {
        attron(COLOR_PAIR(PAIR_GREEN));
        mvprintw(5, 1, "Udalo sie wczytac scenariusz");
        attroff(COLOR_PAIR(PAIR_GREEN));
    }
    else {
        attron(COLOR_PAIR(PAIR_RED));
        mvprintw(5, 1, "%s", err_buf);
        attroff(COLOR_PAIR(PAIR_RED));
    }

    refresh();
    getch();
}

static void ui_run_simulation_loop(Simulation* sim) {
    if (!sim->scenario.is_loaded) {
        clear();
        attron(COLOR_PAIR(PAIR_RED));
        mvprintw(5, 1, "Scenariusz nie zostal zaladowany");
        attroff(COLOR_PAIR(PAIR_RED));
        refresh();
        getch();
    }
    else {
        sim_reset_state(sim);
        clear();
        refresh();
        while (!sim_is_finished(sim)) {
            ui_print_intersection_state(sim);
            int ch = getch();
            if (ch == 'q' || ch == 'Q') {
                break;
            }
            sim_step(sim);
        }
        ui_print_summary(sim);
    }
}

void ui_run_menu(Simulation* sim) {
    int ch;
    do {
        clear();

        attron(COLOR_PAIR(PAIR_HEADER));
        mvprintw(1, 2, " SYMULACJA ");
        attroff(COLOR_PAIR(PAIR_HEADER));

        mvprintw(3, 1, "[1] Wczytaj scenariusz");
        mvprintw(4, 1, "[2] Konfiguracja");
        mvprintw(5, 1, "[3] Start");
        mvprintw(6, 1, "[0] Wyjdz");
        refresh();

        ch = getch();
        switch (ch) {
        case '1':
            ui_load_scenario_menu(sim);
            break;
        case '2':
            ui_configure_params(sim);
            break;
        case '3':
            ui_run_simulation_loop(sim);
            break;
        case '0':
            break;
        }
    } while (ch != '0');
}