#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "base_data.h"
#include "game_map_deprecated.h"

#define RAND_TWO_SIDES(side1, side2) (rand() % (side1 + 1 + side2) - side1)

#define MOVE_CROSS_ROW(start_row, start_col, row_steps) \
    if(row_steps >= 0) \
    { \
        for(int i = 1; i <= row_steps; i ++) \
        { \
            map[start_row + i][start_col] = Road; \
        } \
        down_steps -= row_steps; \
    } \
    else \
    { \
        for(int i = -1; i >= row_steps; i --) \
        { \
            map[start_row + i][start_col] = Road; \
        } \
        up_steps += row_steps; \
    }

#define MOVE_CROSS_COL(start_row, start_col, col_steps) \
    if(col_steps >= 0) \
    { \
        for(int i = 1; i <= col_steps; i ++) \
        { \
            map[start_row][start_col + i] = Road; \
        } \
        right_steps -= col_steps; \
    } \
    else \
    { \
        for(int i = -1; i >= col_steps; i --) \
        { \
            map[start_row][start_col + i] = Road; \
        } \
        left_steps += col_steps; \
    }

bool init_map(int *player_row, int *player_col)
{
    int route_count = rand() % 3 + 1;
    int created_routes_count = 0;
    struct RoutePositions *route_positions = (struct RoutePositions *)malloc(route_count * sizeof(struct RoutePositions));
    if(route_positions == NULL)
    {
        return false;
    }
    // struct RoutePositions new_route_position;
    int start_row, start_col, end_row, end_col;
    int row_steps, col_steps;
    int up_steps, down_steps, left_steps, right_steps;
    while(created_routes_count < route_count)
    {
        start_row = rand() % HEIGHT;
        start_col = rand() % WIDTH;
        end_row = rand() % HEIGHT;
        end_col = rand() % WIDTH;
#ifdef DEBUG
        printf("(%u, %u) -> (%u, %u)\n", start_row, start_col, end_row, end_col);
#endif
        int i;
        for(i = 0; i < created_routes_count; i ++)
        {
            if(route_positions[i].start_row == start_row && route_positions[i].start_col == start_col && 
                route_positions[i].end_row == end_row && route_positions[i].end_col == end_col)
            {
                break;
            }
        }
        if(i < created_routes_count)
        {
            continue;
        }
        if(end_row == start_row && end_col == start_col)
        {
            continue;
        }
        row_steps = end_row - start_row;
        col_steps = end_col - start_col;
        if(row_steps > 0)
        {
            up_steps = rand() % (start_row + 1);
            down_steps = row_steps + up_steps;
        }
        else if(row_steps < 0)
        {
            down_steps = rand() % (HEIGHT - start_row);
            up_steps = -row_steps + down_steps;
        }
        else
        {
            down_steps = up_steps = 0;
        }
        if(col_steps > 0)
        {
            left_steps = rand() % (start_col + 1);
            right_steps = col_steps + left_steps;
        }
        else if(col_steps < 0)
        {
            right_steps = rand() % (WIDTH - start_col);
            left_steps = -col_steps + right_steps;
        }
        else
        {
            right_steps = left_steps = 0;
        }
        map[start_row][start_col] = Road;
        int next_row = start_row, next_col = start_col;
        while(up_steps > 0 || down_steps > 0 || left_steps > 0 || right_steps > 0)
        {
            row_steps = RAND_TWO_SIDES(up_steps, down_steps);
            col_steps = RAND_TWO_SIDES(left_steps, right_steps);
#ifdef DEBUG
            // printf("row_steps = %d, col_steps = %d\n", row_steps, col_steps);
#endif
            if(next_row + row_steps > HEIGHT - 1)
            {
                row_steps = HEIGHT - 1 - next_row;
            }
            else if(next_row + row_steps < 0)
            {
                row_steps = -next_row;
            }
            if(row_steps == 0 && (col_steps >= 0 && col_steps < right_steps))
            {
                col_steps ++;
            }
            if(next_col + col_steps > WIDTH - 1)
            {
                col_steps = WIDTH - 1 - next_col;
            }
            else if(next_col + col_steps < 0)
            {
                col_steps = -next_col;
            }
#ifdef DEBUG
            printf("row_steps = %d, col_steps = %d\n", row_steps, col_steps);
#endif
            if(rand() % 2)
            {
                MOVE_CROSS_ROW(next_row, next_col, row_steps);
                next_row += row_steps;
                MOVE_CROSS_COL(next_row, next_col, col_steps);
                next_col += col_steps;
            }
            else
            {
                MOVE_CROSS_COL(next_row, next_col, col_steps);
                next_col += col_steps;
                MOVE_CROSS_ROW(next_row, next_col, row_steps);
                next_row += row_steps;
            }
#ifdef DEBUG
            // printf("up_steps = %u, down_steps = %u\n", up_steps, down_steps);
            // printf("left_steps = %u, right_steps = %u\n", left_steps, right_steps);
            print_map(start_row, start_col);
#endif
        }
        route_positions[created_routes_count].start_row = start_row;
        route_positions[created_routes_count].start_col = start_col;
        route_positions[created_routes_count].end_row = end_row;
        route_positions[created_routes_count].end_col = end_col;
        map[start_row][start_col] = Box;
        map[end_row][end_col] = Target;
        created_routes_count ++;
    }
    int start_pos_index = rand() % created_routes_count;
    *player_row = route_positions[start_pos_index].start_row;
    *player_col = route_positions[start_pos_index].start_col;
    free(route_positions);
    route_positions = NULL;
#ifdef DEBUG
    putchar('\n');
#endif
    return true;
}
