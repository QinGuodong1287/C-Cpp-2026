#ifndef _EVALUATE_H_
#define _EVALUATE_H_

#include <stdbool.h>

#include "data_structure.h"

int evaluate_map_deprecated(Map map, int new_row, int new_col, Chess chess, Line *lines_tail); // Unsupported, don't try to use it!
int evaluate_single_block(Map map, int new_row, int new_col, Chess new_chess);
void evaluate_map(Map map, Chess chess, LinesChain *lines, BlockScores block_scores);
bool update_block_scores_fully(Map map, Chess chess, LinesChain *lines, BlockScores block_scores, int factor);
bool update_block_scores_partially( // Unsupported, don't try to use it!
    Map map, int new_row, int new_col, Chess chess, LinesChain *lines, BlockScores block_scores, int factor);
Line *seek_chess_line(Map map, int row, int col, Direction direction);
Position *positions_near_line(Map map, Line *line, unsigned int *count); // Unsupported, don't try to use it!

#endif