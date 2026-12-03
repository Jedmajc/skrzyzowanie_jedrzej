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
    /* TODO:
     * 1. Wywolaj initscr(); - jesli zwroci NULL, zwroc false.
     * 2. Ustaw tryb klawiatury:
     *    cbreak();              // znaki od razu bez czekania na Enter
     *    noecho();              // nie wypisuj wciskanych klawiszy
     *    keypad(stdscr, TRUE);  // obsluga strzalek i klawiszy funkcyjnych
     *    curs_set(0);           // ukryj migajacy kursor
     * 3. Jesli has_colors() == TRUE:
     *    start_color();
     *    init_pair(PAIR_DEFAULT, COLOR_WHITE,  COLOR_BLACK);
     *    init_pair(PAIR_GREEN,   COLOR_GREEN,  COLOR_BLACK);
     *    init_pair(PAIR_YELLOW,  COLOR_YELLOW, COLOR_BLACK);
     *    init_pair(PAIR_RED,     COLOR_RED,    COLOR_BLACK);
     *    init_pair(PAIR_HEADER,  COLOR_CYAN,   COLOR_BLACK);
     * 4. Zwroc true.
     */
    return true;
}

void ui_cleanup(void) {
    /* TODO: Wywolaj endwin(); aby przywrocic normalny stan konsoli */
}

/* Funkcja pomocnicza: bezpieczne wczytanie napisu w trybie curses */
static void ui_read_string(int y, int x, const char* prompt, char* out_buf, int max_len) {
    /* TODO:
     * 1. Wypisz prompt: mvprintw(y, x, "%s", prompt);
     * 2. Wlacz echo() i kursor curs_set(1), zrob refresh().
     * 3. Wczytaj tekst przez getnstr(out_buf, max_len - 1);
     * 4. Wylacz noecho() i ukryj kursor curs_set(0).
     */
}

/* Funkcja pomocnicza: wczytanie liczby int z zakresu [min_val, max_val] */
static int ui_read_int(int y, int x, const char* prompt, int min_val, int max_val) {
    /* TODO:
     * W petli:
     * 1. Wyczysc linie: move(y, 0); clrtoeol();
     * 2. Wywolaj ui_read_string(y, x, prompt, buf, INPUT_BUF_SIZE).
     * 3. Sprawdz sscanf(buf, "%d %c", &val, &extra) == 1 oraz zakres [min_val, max_val].
     * 4. Jesli blad, wypisz komunikat na czerwono (PAIR_RED) w linii y + 1 i powtorz.
     * 5. Jesli OK, zwroc val.
     */
    return min_val;
}

/* Funkcja pomocnicza: zwraca numer pary kolorow dla swiatla na danym kierunku */
static int ui_get_light_color_pair(const TrafficLights* lights, Direction dir) {
    /* TODO:
     * Zwroc PAIR_GREEN, PAIR_YELLOW lub PAIR_RED w zaleznosci od
     * lights->current_phase oraz czy dir to N/S czy E/W.
     */
    return PAIR_DEFAULT;
}

/* Funkcja pomocnicza: rysuje samo skrzyzowanie w lewym oknie */
static void ui_draw_map_window(WINDOW* win, const Simulation* sim) {
    /* TODO:
     * 1. werase(win);
     * 2. box(win, 0, 0); // ramka wokol okna
     * 3. mvwprintw(win, 0, 2, " SKRZYZOWANIE ");
     * 4. Narysuj drogi (znaki '|', '-', '+') oraz dla kazdego wlotu:
     *    - wlacz kolor: wattron(win, COLOR_PAIR(color) | A_BOLD);
     *    - wypisz symbol swiatla (np. "[G]", "[Y]", "[R]");
     *    - wylacz kolor: wattroff(win, COLOR_PAIR(color) | A_BOLD);
     *    - wypisz liczbe pojazdow w kolejce (lub narysuj je znakami np. 'o' / '^').
     * 5. wrefresh(win);
     */
}

/* Funkcja pomocnicza: rysuje panel informacyjny w prawym oknie */
static void ui_draw_info_window(WINDOW* win, const Simulation* sim) {
    /* TODO:
     * 1. werase(win);
     * 2. box(win, 0, 0);
     * 3. mvwprintw(win, 0, 2, " INFORMACJE ");
     * 4. Wypisz:
     *    - Krok: sim->current_step / sim->config.max_steps
     *    - Aktualna faze i czas jej trwania
     *    - Obsluzone pojazdy: sim->stats.total_served
     *    - Dlugosci kolejek dla N, S, E, W
     * 5. wrefresh(win);
     */
}

void ui_print_intersection_state(const Simulation* sim) {
    /* TODO:
     * 1. Utworz dwa okna obok siebie:
     *    WINDOW* map_win  = newwin(MAP_WIN_HEIGHT, MAP_WIN_WIDTH, 1, 1);
     *    WINDOW* info_win = newwin(INFO_WIN_HEIGHT, INFO_WIN_WIDTH, 1, MAP_WIN_WIDTH + 2);
     *    (Wskazowka: mozesz je tez tworzyc raz na starcie petli symulacji i niszczyc na koncu!)
     * 2. Wywolaj ui_draw_map_window(map_win, sim) oraz ui_draw_info_window(info_win, sim).
     * 3. Na dole ekranu wypisz podpowiedz klawiszy:
     *    mvprintw(MAP_WIN_HEIGHT + 2, 1, "[SPACJA/ENTER] Nastepny krok | [Q] Przerwij");
     *    refresh();
     * 4. Zwolnij okna przez delwin(map_win); delwin(info_win); (jesli tworzone tu lokalnie).
     */
}

void ui_print_summary(const Simulation* sim) {
    /* TODO:
     * 1. clear();
     * 2. Wypisz naglowek (PAIR_HEADER), liczbe krokow, obsluzonych aut i koncowe kolejki.
     * 3. Wypisz "Nacisnij dowolny klawisz, aby wrocic do menu..."
     * 4. refresh(); getch();
     */
}

static void ui_configure_params(Simulation* sim) {
    /* TODO:
     * clear();
     * Zbierz nowe wartosci dla green_ns_duration, green_ew_duration, yellow_duration, max_steps
     * za pomoca ui_read_int(...).
     */
}

static void ui_load_scenario_menu(Simulation* sim) {
    /* TODO:
     * 1. clear();
     * 2. Wczytaj sciezke pliku przez ui_read_string(...).
     * 3. Wywolaj scenario_load_from_file(&sim->scenario, path, err_buf, ERR_BUF_SIZE).
     *    (Pamietaj, zeby w io_scenario.c nie uzywac printf, tylko zapisac blad do err_buf!)
     * 4. Wypisz komunikat sukcesu (PAIR_GREEN) lub bledu z err_buf (PAIR_RED).
     * 5. refresh(); getch();
     */
}

static void ui_run_simulation_loop(Simulation* sim) {
    /* TODO:
     * 1. Jesli !sim->scenario.is_loaded -> wyswietl ostrzezenie i wroc.
     * 2. sim_reset_state(sim);
     * 3. clear(); refresh();
     * 4. Petla while (!sim_is_finished(sim)):
     *      - ui_print_intersection_state(sim);
     *      - int ch = getch();
     *      - Jesli ch == 'q' || ch == 'Q' -> break;
     *      - sim_step(sim);
     *    (Pozniej w pkt (f) dodasz tu tylko timeout(ms) dla trybu auto i klawisz 'p' dla pauzy!)
     * 5. ui_print_summary(sim);
     */
}

void ui_run_menu(Simulation* sim) {
    /* TODO:
     * Petla do-while:
     * 1. clear();
     * 2. Wypisz tytul projektu oraz opcje:
     *    [1] Wczytaj scenariusz z pliku (pokaz obok status: WCZYTANO / BRAK)
     *    [2] Konfiguracja parametrow
     *    [3] Uruchom symulacje
     *    [0] Wyjscie
     * 3. refresh();
     * 4. Odczytaj pojedynczy klawisz przez int ch = getch(); i obsluz w switch (ch).
     */
}