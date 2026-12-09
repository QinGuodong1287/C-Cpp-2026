#ifndef _EVALUATE_H_
#define _EVALUATE_H_

#define DEBUG

#include "data_structure.h"

int evaluate_map_deprecated(Map map, int new_row, int new_col, Chess chess, Line *lines_tail);
int evaluate_map_new(Map map, int new_row, int new_col, Chess new_chess);
Line *seek_chess_line(Map map, int row, int col, Direction direction, Map checked);
Position *positions_near_line(Map map, Line *line, unsigned int *count);

#endif