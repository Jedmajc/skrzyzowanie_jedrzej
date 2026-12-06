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

/* Maksymalna liczba aut wyswietlanych w jednej kolejce */
#define MAX_VISIBLE_CARS 10
/* Szerokosc jednego auta w konsoli (w znakach) */
#define MAX_CAR_SLOT_WIDTH 10

/* Wymiary okien w widoku symulacji [znaki] */
#define MAP_WIN_HEIGHT (MAX_VISIBLE_CARS * 2 + 7)
#define MAP_WIN_WIDTH  (MAX_VISIBLE_CARS * MAX_CAR_SLOT_WIDTH + 7)
#define INFO_WIN_HEIGHT 20
#define INFO_WIN_WIDTH  30

/* Odstep poziomy miedzy sasiednimi pasami na wlotach N/S [znaki] */
#define LANE_SPACING_X 7

/* Odstep poczatku kolejek od srodka skrzyzowania [wiersze / znaki] */
#define CENTER_OFFSET_Y 3
#define CENTER_OFFSET_X 16

/* Opoznienie miedzy krokami w trybie automatycznym [ms] */
#define AUTO_STEP_DELAY_MS 500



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

static void ui_draw_approach_cars(WINDOW* win, const Approach* appr, int cy, int cx) {
    int total_ns_width = (appr->lane_count - 1) * LANE_SPACING_X;

    for (int l = 0; l < appr->lane_count; l++) {
        const QueueNode* node = appr->lanes[l].queue.head;
        int i = 0;
        int cur_x;
        if (appr->dir == DIR_EAST) {
            cur_x = cx + CENTER_OFFSET_X;
        }
        else {
            cur_x = cx - CENTER_OFFSET_X;
        }
        int lane_cx = cx - (total_ns_width / 2) + l * LANE_SPACING_X;
        int lane_y = cy - (appr->lane_count / 2) + l;

        while (node != NULL && i < MAX_VISIBLE_CARS) {
            char buf[CAR_LENGTH_BUFFOR];
            int len = snprintf(buf, sizeof(buf), "%d:%d", node->vehicle.id, node->vehicle.arrival_step);

            int y = cy;
            int x = cx;

            switch (appr->dir) {
            case DIR_NORTH:
                y = cy - CENTER_OFFSET_Y - i;
                x = lane_cx - (len / 2);
                break;
            case DIR_SOUTH:
                y = cy + CENTER_OFFSET_Y + i;
                x = lane_cx - (len / 2);
                break;
            case DIR_WEST:
                y = lane_y;
                cur_x -= len;
                x = cur_x;
                cur_x -= 1;
                break;
            case DIR_EAST:
                y = lane_y;
                x = cur_x;
                cur_x += len + 1;
                break;
            }

            if (y < 1 || y >= MAP_WIN_HEIGHT - 1 || x < 1 || x + len >= MAP_WIN_WIDTH - 1) {
                break;
            }

            mvwprintw(win, y, x, "%s", buf);
            node = node->next;
            i++;
        }
    }
}

/* Funkcja pomocnicza: rysuje samo skrzyzowanie w lewym oknie */
static void ui_draw_map_window(WINDOW* win, const Simulation* sim) {
    werase(win);
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " SKRZYZOWANIE ");

    int cy = MAP_WIN_HEIGHT / 2;
    int cx = MAP_WIN_WIDTH / 2;

    mvwprintw(win, cy, cx, "+");

    const int light_y[DIRECTION_COUNT] = { cy - 1, cy + 1, cy, cy };
    const int light_x[DIRECTION_COUNT] = { cx - 1, cx - 1, cx + 3, cx - 5 };
    const char* labels[DIRECTION_COUNT] = { "[N]", "[S]", "[E]", "[W]" };

    for (int d = 0; d < DIRECTION_COUNT; d++) {
        int color = ui_get_light_color_pair(&sim->lights, (Direction)d);

        wattron(win, COLOR_PAIR(color));
        mvwprintw(win, light_y[d], light_x[d], "%s", labels[d]);
        wattroff(win, COLOR_PAIR(color));

        ui_draw_approach_cars(win, &sim->approaches[d], cy, cx);
    }

    wrefresh(win);
}

/* Funkcja pomocnicza: rysuje panel informacyjny w prawym oknie */
static void ui_draw_info_window(WINDOW* win, const Simulation* sim) {
    const char dir_labels[DIRECTION_COUNT] = { 'N', 'S', 'E', 'W' };

    werase(win);
    box(win, 0, 0);
    mvwprintw(win, 0, 1, " INFORMACJE ");
    mvwprintw(win, 2, 1, "Krok: %d / %d", sim->current_step, sim->config.max_steps);
    mvwprintw(win, 3, 1, "Obsluzone:  %d", sim->stats.total_served);
    mvwprintw(win, 4, 1, "Oczekujace: ");

    for (int a = 0; a < DIRECTION_COUNT; a++) {
        mvwprintw(win, 5+a, 1, "%c: %d", dir_labels[a], ui_count_approach_vehicles(&sim->approaches[a]));
    }

    mvwprintw(win, 16, 1, "Czy losowe: %s", sim->config.use_random_traffic?"TAK":"NIE");
    if (sim->config.use_random_traffic) {
        mvwprintw(win, 18, 1, "Ziarno: %d ", sim->active_seed);
    }

    wrefresh(win);

}

void ui_print_intersection_state(const Simulation* sim) {
    resize_term(0, 0);
    clear();

    WINDOW* map_win = newwin(MAP_WIN_HEIGHT, MAP_WIN_WIDTH, 1, 1);
    WINDOW* info_win = newwin(INFO_WIN_HEIGHT, INFO_WIN_WIDTH, 1, MAP_WIN_WIDTH + 2);

    if (map_win == NULL || info_win == NULL) {
        mvprintw(1, 1, "Okno konsoli jest za male, powieksz okno konsoli");
        refresh();
        if (map_win) {
            delwin(map_win);
        }
        if (info_win) {
            delwin(info_win);
        }
        return;
    }

    mvprintw(MAP_WIN_HEIGHT + 2, 1, "Tryb: %s | [SPACJA/ENTER] Nastepny krok | [A/P] Zmien miedzy AUTO/KROKI | [S] Zapisz stan | [Q] Przerwij", sim->is_running ? "AUTO" : "PAUZA");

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
    mvprintw(2, 1, "Wykonane kroki:  %d", sim->current_step);
    mvprintw(3, 1, "Obsluzone:  %d", sim->stats.total_served);
    mvprintw(4, 1, "Kolejka koncowa / maksymalna:");
    for (int a = 0; a < DIRECTION_COUNT; a++) {
        mvprintw(5 + a, 1, "%c: %d (maksymalna: %d), obsluzone: %d", dir_labels[a], ui_count_approach_vehicles(&sim->approaches[a]), sim->stats.max_queue_len[a], sim->stats.served_per_dir[a]);
    }
    if (sim->stats.total_served) {
        mvprintw(9, 1, "Sredni czas oczekiwania: %.2f", (double)sim->stats.total_wait_time / sim->stats.total_served);
    }
    else {
        mvprintw(9, 1, "Sredni czas oczekiwania: brak");
    }
    mvprintw(20, 1, "Wcisnij dowolny przycisk zeby wrocic do menu: ");
    refresh();
    getch();
}

static void ui_configure_params(Simulation* sim) {
    const char dir_labels[DIRECTION_COUNT] = { 'N', 'S', 'E', 'W' };
    
    clear();
    attron(COLOR_PAIR(PAIR_HEADER));
    mvprintw(1, 2, " KONFIGURACJA SYMULACJI ");
    attroff(COLOR_PAIR(PAIR_HEADER));

    sim->config.green_ns_duration = ui_read_int(3, 2, "Czas zielonego swiatla dla kierunkow N/S (1-100) ", 1, 100);
    sim->config.green_ew_duration = ui_read_int(5, 2, "Czas zielonego swiatla dla kierunkow E/W (1-100) ", 1, 100);
    sim->config.yellow_duration = ui_read_int(7, 2, "Czas zoltego swiatla(1-100) ", 1, 100);
    sim->config.max_steps = ui_read_int(9, 2, "Ile krokow w symulacji (1-10000) ", 1, 10000);

    for (int d = 0; d < DIRECTION_COUNT; d++) {
        char buf[INPUT_BUF_SIZE];
        snprintf(buf, sizeof(buf), "Liczba pasow we wlocie %c: (1-%d)", dir_labels[d], MAX_LANES_PER_APPROACH);
        sim->config.lanes_count[d] = ui_read_int(11 + d * 2, 2, buf , 1, MAX_LANES_PER_APPROACH);
    }

    attron(COLOR_PAIR(PAIR_GREEN));
    mvprintw(20, 2, "Zapisano konfiguracje, nacisnij dowolny klawisz aby isc dalej");
    attroff(COLOR_PAIR(PAIR_GREEN));
    refresh();
    getch();

}

static void ui_configure_random_traffic(Simulation* sim) {
    const char dir_labels[DIRECTION_COUNT] = { 'N', 'S', 'E', 'W' };
    clear();
    attron(COLOR_PAIR(PAIR_HEADER));
    mvprintw(1, 2, " KONFIGURACJA LOSOWEGO RUCHU ");
    attroff(COLOR_PAIR(PAIR_HEADER));

    int tmp = ui_read_int(3, 2, "Rodzaj symulacji: (0 - scenariusz | 1 - losowa)", 0, 1);
    sim->config.use_random_traffic = (tmp == 1);

    if (sim->config.use_random_traffic) {
        sim->config.random_seed = ui_read_int(5, 2, "Podaj ziarno do losowania z zakresu [1-10000] (0 - losowe ziarno) ", 0, 10000);
        for (int d = 0; d < DIRECTION_COUNT; d++) {
            char buf[INPUT_BUF_SIZE];
            snprintf(buf, sizeof(buf), "Prawdopodobeinstwo pojawienia sie auta na wlocie %c: (0-%d)", dir_labels[d], PROB_MAX);
            sim->config.spawn_prob[d] = ui_read_int(7 + d * 2, 2, buf, 1, PROB_MAX);
        }
    }
}

static void ui_load_scenario_menu(Simulation* sim) {
    clear();

    char path[MAX_PATH_LENGTH];
    char err_buf[ERR_BUF_SIZE];
    ui_read_string(2, 2, "Podaj sciezke do pliku ze scenariuszem: ", path, MAX_PATH_LENGTH);
    if (scenario_load_from_file(&sim->scenario, path, err_buf, ERR_BUF_SIZE)) {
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



static void ui_run_simulation_loop(Simulation* sim, bool reset_before_start) {
    if (reset_before_start&& !sim->config.use_random_traffic && !sim->scenario.is_loaded) {
        clear();
        attron(COLOR_PAIR(PAIR_RED));
        mvprintw(5, 1, "Scenariusz nie zostal zaladowany");
        attroff(COLOR_PAIR(PAIR_RED));
        refresh();
        getch();
    }
    else {
        if (reset_before_start) {
            sim_reset_state(sim);
        }
        clear();
        refresh();
        while (!sim_is_finished(sim)) {
            ui_print_intersection_state(sim);
            if (sim->is_running) {
                timeout(AUTO_STEP_DELAY_MS);
            }
            else {
                timeout(-1);
            }
            int ch = getch();
            if (ch == KEY_RESIZE) {
                continue;
            }
            if (ch == 'p' || ch == 'P' || ch == 'a' || ch == 'A') {
                sim->is_running = !sim->is_running;
                continue;
            }
            if (ch == 's' || ch == 'S') {
                sim->is_running = false;
                timeout(-1);
                clear();
                char path[MAX_PATH_LENGTH];
                ui_read_string(2, 1, "Podaj sciezke do pliku zapisu stanu", path, MAX_PATH_LENGTH);
                if (sim_save_state(sim, path)) {
                    attron(COLOR_PAIR(PAIR_GREEN));
                    mvprintw(5, 1, "Udalo sie zapisac stan");
                    attroff(COLOR_PAIR(PAIR_GREEN));
                }
                else {
                    attron(COLOR_PAIR(PAIR_RED));
                    mvprintw(5, 1, "Nie udalo sie zapisac stanu");
                    attroff(COLOR_PAIR(PAIR_RED));
                    
                }
                getch();
                continue;
            }
            if (ch == 'q' || ch == 'Q') {
                break;
            }
            if (sim->is_running && ch == ERR) {
                sim_step(sim);
            }else if (!sim->is_running && (ch == '\n' || ch == '\r' || ch == ' ')) {
                sim_step(sim);
            }
        }
        timeout(-1);
        ui_print_summary(sim);
    }
}

static void ui_load_state_menu(Simulation* sim) {
    clear();

    char path[MAX_PATH_LENGTH];
    ui_read_string(2, 1, "Wpisz sciezke do pliku ze stanem: ", path, MAX_PATH_LENGTH);
    if (sim_load_state(sim, path)) {
        attron(COLOR_PAIR(PAIR_GREEN));
        mvprintw(5, 1, "Udalo sie wczytac stan");
        attroff(COLOR_PAIR(PAIR_GREEN));
        refresh();
        getch();
        ui_run_simulation_loop(sim, false);
    }
    else {
        attron(COLOR_PAIR(PAIR_RED));
        mvprintw(5, 1, "Nie udalo sie wczytac stanu");
        attroff(COLOR_PAIR(PAIR_RED));
        refresh();
        getch();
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
        mvprintw(4, 1, "[2] Konfiguracja skrzyzowania");
        mvprintw(5, 1, "[3] Konfiguracja loswego ruchu");
        mvprintw(6, 1, "[4] Start");
        mvprintw(7, 1, "[5] Wczytaj stan syumlacji");
        mvprintw(8, 1, "[0] Wyjdz");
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
            ui_configure_random_traffic(sim);
            break;
        case '4':
            ui_run_simulation_loop(sim, true);
            break;
        case '5':
            ui_load_state_menu(sim);
            break;
        case '0':
            break;
        }
    } while (ch != '0');
}