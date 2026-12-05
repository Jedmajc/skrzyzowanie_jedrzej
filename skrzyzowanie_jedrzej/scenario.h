#ifndef SCENARIO_H
#define SCENARIO_H

#include <stdbool.h>
#include "types.h"
#include <stddef.h>

#define INITIAL_SCENARIO_CAPACITY 16;

void scenario_init(Scenario* sc);
void scenario_free(Scenario* sc);
bool scenario_load_from_file(Scenario* sc, const char* filepath, char* err_buf, size_t err_size);
bool parse_direction_char(char c, Direction* out_dir);

#endif