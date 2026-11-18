#ifndef _GAME_MAP_DEPRECATED_H_
#define _GAME_MAP_DEPRECATED_H_

#include <stdbool.h>

#define DEBUG

#include "base_data.h"

struct RoutePositions
{
    int start_row;
    int start_col;
    int end_row;
    int end_col;
};

enum BlockType map[HEIGHT][WIDTH] = {Blank};

bool init_map(int *player_row, int *player_col);
void print_map(int player_row, int player_col);
void player_move(int* player_row, int* player_col, bool *game_end);

#endif