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

static void ui_draw_approach_cars(WINDOW* win, const Approach* appr, Direction dir, int cy, int cx) {
    const QueueNode* node = appr->lanes[0].queue.head;
    int i = 0;
    int cur_x;
    if (appr->dir == DIR_EAST) {
        cur_x = cx + 7;
    }
    else {
        cur_x = cx - 6;
    }

    while (node != NULL && i < MAX_VISIBLE_CARS) {
        char buf[CAR_LENGTH_BUFFOR];
        int id = node->vehicle.id;
        int step = node->vehicle.arrival_step;
        int len = snprintf(buf, sizeof(buf), "%d:%d", node->vehicle.id, node->vehicle.arrival_step);

        int y = cy;
        int x = cx;

        switch (appr->dir) {
        case DIR_NORTH:
            y = cy - 2 - i;
            x = cx - (len/2);
            break;
        case DIR_SOUTH:
            y = cy + 2 + i;
            x = cx - (len / 2);
            break;
        case DIR_WEST:
            y = cy;
            cur_x -= len;
            x = cur_x;
            cur_x -= 1;
            break;
        case DIR_EAST:
            y = cy;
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

        ui_draw_approach_cars(win, &sim->approaches[d], (Direction)d, cy, cx);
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
    wrefresh(win);

}

void ui_print_intersection_state(const Simulation* sim) {
    resize_term(0, 0);
    clear();

    WINDOW* map_win = newwin(MAP_WIN_HEIGHT, MAP_WIN_WIDTH, 1, 1);
    WINDOW* info_win = newwin(INFO_WIN_HEIGHT, INFO_WIN_WIDTH, 1, MAP_WIN_WIDTH + 2);

    if (map_win == NULL || info_win == NULL) {
        mvprintw(1, 1, "Okno konsoli jest za male, powieksz okno lub zmniejsz liczbe wyswietlanych aut");
        refresh();
        if (map_win) {
            delwin(map_win);
        }
        if (info_win) {
            delwin(info_win);
        }
        return;
    }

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
    mvprintw(2, 1, "Wykonane kroki:  %d", sim->current_step);
    mvprintw(3, 1, "Obsluzone:  %d", sim->stats.total_served);
    mvprintw(4, 1, "Kolejka koncowa / maksymalna:");
    for (int a = 0; a < DIRECTION_COUNT; a++) {
        mvprintw(5 + a, 1, "%c: %d (maksymalna: %d)", dir_labels[a], ui_count_approach_vehicles(&sim->approaches[a]), sim->stats.max_queue_len[a]);
    }
    mvprintw(12, 1, "Wcisnij dowolny przycisk zeby wrocic do menu: ");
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
            if (ch == KEY_RESIZE) {
                continue;
            }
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