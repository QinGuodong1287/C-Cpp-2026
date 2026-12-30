#include "evaluate.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "data_structure.h"
#include "constants.h"
#include "base_functions.h"
#include "io_functions.h"

int evaluate_map_deprecated(Map map, int new_row, int new_col, Chess chess, Line *lines_tail)
{
    int score = 0;
    if(chess == Blank || lines_tail == NULL)
    {
        return 0;
    }
    MapPtr checked = new_map();
    if(checked == NULL)
    {
        return 0;
    }
    BlockScoresPtr block_scores = NULL;
    // 扫描对方棋子连线情况
    LinesChain lines;
    init_lines_chain(&lines);
    for(int row = 0; row < MAP_ROWS; row ++)
    {
        for(int col = 0; col < MAP_COLS; col ++)
        {
            if(chess == Black && map[row][col].chess != White)
            {
                continue;
            }
            else if(chess == White && map[row][col].chess != Black)
            {
                continue;
            }
            int mask = directions_mask(row, col);
            for(Direction direction = Direction_N; direction < Direction_MAX; direction ++)
            {
                if(mask & (1 << direction))
                {
                    continue;
                }
                if(map[row][col].lines[direction % 4] != NULL)
                {
                    continue;
                }
                // 构建一条棋子连线
                // Line *new_line = seek_chess_line(map, row, col, direction, checked);
                Line *new_line = seek_chess_line(map, row, col, direction);
                if(new_line == NULL)
                {
                    goto cleanup;
                }
                if(new_line->blocks_count <= 1)
                {
                    free_line_object(&new_line);
                    continue;
                }
                append_line_to_chain(&lines, new_line);
                map[row][col].lines[direction % 4] = new_line;
            }
        }
    }
    // 根据对方棋子连线情况，计算当前棋子落子位置的得分
    unsigned int max_in_lines_chess_count;
    for(max_in_lines_chess_count = 5; max_in_lines_chess_count > 0; max_in_lines_chess_count --)
    {
        if(lines.lines_counter[max_in_lines_chess_count] > 0)
        {
            break;
        }
    }
    if(max_in_lines_chess_count >= 5)
    {
        score = 0;
        goto cleanup;
    }
    block_scores = new_block_scores();
    if(block_scores == NULL)
    {
        goto cleanup;
    }
    memset(block_scores, 0, BLOCK_SCORES_SIZE);
    Line *line = lines.head.next;
    while(line != NULL)
    {
        ;
        line = line->next;
    }
cleanup:
    if(block_scores != NULL)
    {
        free(block_scores);
        block_scores = NULL;
    }
    free_map(&checked);
    clear_lines_chain(&lines);
    return score;
}

int evaluate_single_block(Map map, int new_row, int new_col, Chess new_chess)
{
    if(new_row < 0 || new_row >= MAP_ROWS || new_col < 0 || new_col >= MAP_COLS)
    {
        return -1;
    }
    else if(map[new_row][new_col].chess != Blank)
    {
        return -1;
    }
    BlockScoresPtr block_scores = new_block_scores();
    if(block_scores == NULL)
    {
        return -1;
    }
    memset(block_scores, 0, BLOCK_SCORES_SIZE);
    evaluate_map(map, new_chess, NULL, block_scores);
    int score = block_scores[new_row][new_col] >> 1;
    free(block_scores);
    block_scores = NULL;
    return score;
}

void evaluate_map(Map map, Chess new_chess, LinesChain *lines, BlockScores block_scores)
{
    Chess opponent_chess;
    if(new_chess == Black)
    {
        opponent_chess = White;
    }
    else if(new_chess == White)
    {
        opponent_chess = Black;
    }
    else
    {
        return;
    }
    update_block_scores_fully(map, opponent_chess, lines, block_scores, 3);
    update_block_scores_fully(map, new_chess, lines, block_scores, 2);
}

// Updates the scores of expanding advantages.
bool update_block_scores_fully(Map map, Chess chess, LinesChain *lines, BlockScores block_scores, int factor)
{
    int score = 0;
    if(chess != Black && chess != White)
    {
        return false;
    }
    /*
    MapPtr checked = new_map();
    if(checked == NULL)
    {
        uni_print_err("Cannot allocate memory for checked map.\n");
        return false;
    }
    */
    LinesChain *p_lines = lines;
    if(lines == NULL)
    {
        lines = (LinesChain *)malloc(sizeof(LinesChain));
        init_lines_chain(lines);
    }
    if(lines == NULL)
    {
        uni_print_err("Cannot allocate memory for lines chain.\n");
        return false;
    }
    bool block_scores_created = false;
    if(block_scores == NULL)
    {
        block_scores = new_block_scores();
        memset(block_scores, 0, BLOCK_SCORES_SIZE);
        block_scores_created = true;
    }
    if(block_scores == NULL)
    {
        // free_map(&checked);
        if(p_lines == NULL)
        {
            clear_lines_chain(lines);
            free(lines);
        }
        uni_print_err("Cannot allocate memory for scores of blocks.\n");
        return false;
    }
    // 记录棋子连线情况
    for(int row = 0; row < MAP_ROWS; row ++)
    {
        for(int col = 0; col < MAP_COLS; col ++)
        {
            if(map[row][col].chess == Blank)
            {
                continue;
            }
            // block_scores[row][col] = -1;
            if(map[row][col].chess == Black)
            {
                block_scores[row][col] = -1;
            }
            else if(map[row][col].chess == White)
            {
                block_scores[row][col] = -2;
            }
            else
            {
                block_scores[row][col] = 0;
            }
            for(Direction direction = Direction_N; direction < Direction_S; direction ++)
            {
                if(map[row][col].lines[direction] != NULL)
                {
                    continue;
                }
                Line *new_line = seek_chess_line(map, row, col, direction);
                if(new_line != NULL)
                {
                    append_line_to_chain(lines, new_line);
                    map[row][col].lines[direction] = new_line;
                }
            }
        }
    }
    // 更新block_scores（每个格子的分数）
    for(int row = 0; row < MAP_ROWS; row ++)
    {
        for(int col = 0; col < MAP_COLS; col ++)
        {
            if(map[row][col].chess != chess)
            {
                continue;
            }
            for(Direction direction = Direction_N; direction < Direction_MAX; direction ++)
            {
                Line *line = map[row][col].lines[direction % 4];
                if(line == NULL)
                {
                    continue;
                }
                unsigned int in_line_chess_count = line->blocks_count;
                if(in_line_chess_count == 0 || in_line_chess_count >= 5) // Be cautious to overflow.
                {
                    continue;
                }
                int first_score = base_scores[in_line_chess_count + 1];
                // int reduce_score = base_scores[in_line_chess_count];
                int reduce_score = first_score / 5;
                if(reduce_score <= 0)
                {
                    reduce_score = 1;
                }
                int cur_row = row, cur_col = col;
                adjust_pos_func adjustor = adjustors[direction];
                for(unsigned int i = 1; i <= 5; i ++)
                {
                    adjustor(&cur_row, &cur_col);
                    if(cur_row < 0 || cur_row >= MAP_ROWS || cur_col < 0 || cur_col >= MAP_COLS)
                    {
                        break;
                    }
                    if(first_score <= 0 || map[cur_row][cur_col].chess != Blank)
                    {
                        break;
                    }
                    block_scores[cur_row][cur_col] += first_score * factor;
                    first_score -= reduce_score;
                }
            }
        }
    }
    // 记录最终分数
    /*
#ifdef DEBUG
    puts("Scores of blocks:");
    for(int row = 0; row < MAP_ROWS; row ++)
    {
        for(int col = 0; col < MAP_COLS; col ++)
        {
            printf("%d\t", block_scores[row][col]);
        }
        putchar('\n');
    }
    fflush(stdout);
#endif
*/
    if(block_scores_created)
    {
        free(block_scores);
        block_scores = NULL;
    }
    // free_map(&checked);
    if(p_lines == NULL)
    {
        clear_lines_chain(lines);
        free(lines);
        lines = NULL;
    }
    return true;
}

bool update_block_scores_partially(
    Map map, int new_row, int new_col, Chess chess, LinesChain *lines, BlockScores block_scores, int factor)
{
    if(new_row < 0 || new_row >= MAP_ROWS || new_col < 0 || new_col >= MAP_COLS)
    {
        return false;
    }
    else if(chess != Black && chess != White)
    {
        return false;
    }
    else if(map[new_row][new_col].chess != Blank)
    {
        return false;
    }
    if(lines == NULL || block_scores == NULL)
    {
        return false;
    }
    block_scores[new_row][new_col] = -1;
#ifdef DEBUG
    puts("Scores of blocks:");
    for(int row = 0; row < MAP_ROWS; row ++)
    {
        for(int col = 0; col < MAP_COLS; col ++)
        {
            printf("%d\t", block_scores[row][col]);
        }
        putchar('\n');
    }
    fflush(stdout);
#endif
    return false;
}

// The position (row, col) can be not the edge position of a line.
Line *seek_chess_line(Map map, int row, int col, Direction direction)
{
    Line *line = new_line_object();
    if(line == NULL)
    {
        uni_print_err("Cannot allocate memory for a new line.\n");
        return NULL;
    }
    if(map[row][col].chess == Blank || direction < Direction_N || direction >= Direction_MAX)
    {
        return line;
    }
    Chess chess = map[row][col].chess;
    int chess_count = 1;
    // 往连线内添加棋子位置
    // init_block(&checked[row][col], chess);
    // append_position_to_line(line, row, col);
    append_block_to_line(line, row, col, &map[row][col]);
    for(direction %= 4; direction < Direction_MAX; direction += 4)
    {
        int cur_row = row, cur_col = col;
        adjust_pos_func adjustor = adjustors[direction];
        // 往连线内添加棋子位置
        for(; chess_count < 5; chess_count ++)
        {
            adjustor(&cur_row, &cur_col);
            if((cur_row < 0 || cur_row >= MAP_ROWS) || (cur_col < 0 || cur_col >= MAP_COLS))
            {
                break;
            }
            if(map[cur_row][cur_col].chess != chess)
            {
                break;
            }
            // init_block(&checked[cur_row][cur_col], chess);
            // append_position_to_line(line, cur_row, cur_col);
            append_block_to_line(line, cur_row, cur_col, &map[cur_row][cur_col]);
        }
    }
    if(chess_count > 1)
    {
        line->direction = (Direction)(direction % 4);
    }
    return line;
}

Position *positions_near_line(Map map, Line *line, unsigned int *count)
{
    if(line == NULL || count == NULL || line->blocks_count <= 1)
    {
        return NULL;
    }
    Position pos_min = line->positions[0], pos_max = line->positions[0];
    int col_min = line->positions[0].col, col_max = line->positions[0].col;
    unsigned int row_min_index = 0, row_max_index = 0;
    unsigned int col_min_index = 0, col_max_index = 0;
    for(unsigned int i = 1; i < line->blocks_count; i ++)
    {
        if(line->positions[i].row < pos_min.row)
        {
            pos_min.row = line->positions[i].row;
            row_min_index = i;
        }
        if(line->positions[i].row > pos_max.row)
        {
            pos_max.row = line->positions[i].row;
            row_max_index = i;
        }
        if(line->positions[i].col < pos_min.col)
        {
            pos_min.col = line->positions[i].col;
            col_min_index = i;
        }
        if(line->positions[i].col > pos_max.col)
        {
            pos_max.col = line->positions[i].col;
            col_max_index = i;
        }
    }
    Position *result = NULL;
    if(pos_max.col > pos_min.col)
    {
        if(directions_mask(line->positions[col_min_index].row, line->positions[col_min_index].col))
        {
            ;
        }
    }
    else
    {
        if(directions_mask(line->positions[row_min_index].row, line->positions[row_min_index].col))
        {
            *count = 1;
            result = (Position *)malloc(sizeof(Position));
            if(result == NULL)
            {
                return NULL;
            }
            result[0].row = pos_max.row + 1;
            result[0].col = pos_min.col;
        }
        else if(directions_mask(line->positions[row_max_index].row, line->positions[row_max_index].col))
        {
            *count = 1;
            result = (Position *)malloc(sizeof(Position));
            if(result == NULL)
            {
                return NULL;
            }
            result[0].row = pos_min.row - 1;
            result[0].col = pos_min.col;
        }
        else
        {
            *count = 2;
            result = (Position *)malloc(2 * sizeof(Position));
            if(result == NULL)
            {
                return NULL;
            }
            result[0].row = pos_min.row - 1;
            result[0].col = pos_min.col;
            result[1].row = pos_max.row + 1;
            result[1].col = pos_max.col;
        }
    }
    return result;
}
