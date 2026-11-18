#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <conio.h>

#include "system_interface.h"
#include "base_data.h"

bool read_map_from_file(
    enum BlockType ***game_map, enum BlockType ***box_map, int *map_row, int *map_col, int *targets_count,
    int *player_row, int *player_col
);
void print_map(
    enum BlockType **game_map, enum BlockType **box_map, int map_row, int map_col,
    int player_row, int player_col, int achieved_count, int targets_count
);
bool player_move(
    enum BlockType **game_map, enum BlockType **box_map, int map_row, int map_col,
    int *player_row, int *player_col, bool *game_end, int *achieved_count
);
void free_map(enum BlockType ***game_map, enum BlockType ***box_map, int map_row);

int main()
{
    int player_row, player_col;
    int map_row, map_col;
    srand((unsigned int)time(NULL));
    printf("hello world!\n");
    enum BlockType **game_map = NULL, **box_map = NULL;
    int targets_count, achieved_count = 0;
    if(!read_map_from_file(&game_map, &box_map, &map_row, &map_col, &targets_count, &player_row, &player_col))
    {
        fprintf(stderr, "Failed to initialize game map.\n");
        return 1;
    }
    // print_map(game_map, box_map, map_row, map_col, player_row, player_col, achieved_count, targets_count);
    bool game_end = false;
    while(!game_end)
    {
        clear_screen();
        print_map(game_map, box_map, map_row, map_col, player_row, player_col, achieved_count, targets_count);
        player_move(game_map, box_map, map_row, map_col, &player_row, &player_col, &game_end, &achieved_count);
        if(achieved_count == targets_count)
        {
            game_end = true;
        }
    }
    clear_screen();
    print_map(game_map, box_map, map_row, map_col, player_row, player_col, achieved_count, targets_count);
    if(achieved_count == targets_count)
    {
        printf("You are win!\n");
    }
    free_map(&game_map, &box_map, map_row);
    return 0;
}

bool read_map_from_file(enum BlockType ***game_map, enum BlockType ***box_map, int *map_row, int *map_col, int *targets_count,
    int *player_row, int *player_col)
{
    if(game_map == NULL || box_map == NULL || map_row == NULL || map_col == NULL || targets_count == NULL || player_row == NULL || player_col == NULL)
    {
        fprintf(stderr, "Some of pointers are NULL when initializing game map.\n");
        return false;
    }
    FILE *map_file;
    if((map_file = fopen("map.txt", "r")) == NULL)
    {
        fprintf(stderr, "Cannot read map data from file \"map.txt\".\n");
        return false;
    }
    enum BlockType **new_game_map = NULL, **new_box_map = NULL;
    int expected_row_count, expected_col_count;
    int new_player_row = -1, new_player_col = -1;
    char ch;
    if(fscanf(map_file, "%d%d", &expected_row_count, &expected_col_count) < 2)
    {
        fprintf(stderr, "An error occurred when reading the game map's size.\n");
        goto init_failed;
    }
    else if(expected_row_count <= 0 || expected_col_count <= 0)
    {
        fprintf(stderr, "The game map's size is invalid (row count = %d, col count = %d)\n", expected_row_count, expected_col_count);
        goto init_failed;
    }
    while((ch = fgetc(map_file)) != EOF)
    {
        if(ch == '\n')
        {
            break;
        }
    }
    new_game_map = (enum BlockType **)malloc(expected_row_count * sizeof(enum BlockType *));
    new_box_map = (enum BlockType **)malloc(expected_row_count * sizeof(enum BlockType *));
    if(new_game_map == NULL || new_box_map == NULL)
    {
        fprintf(stderr, "Cannot allocate memory to create game map.\n");
        goto init_failed;
    }
    memset(new_game_map, 0, expected_row_count * sizeof(enum BlockType *));
    memset(new_box_map, 0, expected_row_count * sizeof(enum BlockType *));
    int row_count = 0, col_count = 0, new_targets_count = 0;
    for(int row = 0; row < expected_row_count; row ++)
    {
        new_game_map[row] = (enum BlockType *)malloc(expected_col_count * sizeof(enum BlockType));
        new_box_map[row] = (enum BlockType *)malloc(expected_col_count * sizeof(enum BlockType));
        if(new_game_map[row] == NULL || new_box_map[row] == NULL)
        {
            fprintf(stderr, "Cannot allocate memory to create game map.\n");
            goto init_failed;
        }
    }
    while((ch = fgetc(map_file)) != EOF)
    {
        if(row_count >= expected_row_count)
        {
            break;
        }
        if(ch != '\n')
        {
            if(col_count < expected_col_count)
            {
                switch(ch)
                {
                case PLAYER:
                    if(new_player_row == -1 || new_player_col == -1)
                    {
                        new_player_row = row_count;
                        new_player_col = col_count;
                    }
                    new_game_map[row_count][col_count] = Road;
                    new_box_map[row_count][col_count] = Road;
                    break;
                case WALL:
                    new_game_map[row_count][col_count] = Wall;
                    new_box_map[row_count][col_count] = Road;
                    break;
                case ROAD:
                    new_game_map[row_count][col_count] = Road;
                    new_box_map[row_count][col_count] = Road;
                    break;
                case BOX:
                    new_game_map[row_count][col_count] = Road;
                    new_box_map[row_count][col_count] = Box;
                    break;
                case TARGET:
                    new_game_map[row_count][col_count] = Target;
                    new_box_map[row_count][col_count] = Road;
                    new_targets_count++;
                    break;
                default:
                    new_game_map[row_count][col_count] = Blank;
                    new_box_map[row_count][col_count] = Road;
                    break;
                }
                col_count ++;
            }
            else
            {
                while((ch = fgetc(map_file)) != EOF)
                {
                    if(ch == '\n')
                    {
                        break;
                    }
                }
                row_count ++;
                col_count = 0;
            }
        }
        else
        {
            for(; col_count < expected_col_count; col_count ++)
            {
                new_game_map[row_count][col_count] = Blank;
                new_box_map[row_count][col_count] = Road;
            }
            row_count ++;
            col_count = 0;
        }
    }
    if(col_count > 0)
    {
        row_count ++;
    }
    if(row_count < expected_row_count)
    {
        fprintf(stderr, "Expected %d rows, got %d rows.\n", expected_row_count, row_count);
        goto init_failed;
    }
    *game_map = new_game_map;
    *box_map = new_box_map;
    *map_row = row_count;
    *map_col = col_count;
    *targets_count = new_targets_count;
    *player_row = new_player_row;
    *player_col = new_player_col;
    fclose(map_file);
    return true;
init_failed:
    fclose(map_file);
    if(new_game_map != NULL)
    {
        for(int row = 0; row < expected_row_count; row ++)
        {
            if(new_game_map[row] != NULL)
            {
                free(new_game_map[row]);
                new_game_map[row] = NULL;
            }
        }
        free(new_game_map);
        new_game_map = NULL;
    }
    if(new_box_map != NULL)
    {
        for(int row = 0; row < expected_row_count; row ++)
        {
            if(new_box_map[row] != NULL)
            {
                free(new_box_map[row]);
                new_box_map[row] = NULL;
            }
        }
        free(new_box_map);
        new_box_map = NULL;
    }
    return false;
}

void print_map(
    enum BlockType **game_map, enum BlockType **box_map, int map_row, int map_col,
    int player_row, int player_col, int achieved_count, int targets_count
)
{
    for(int row = 0; row < map_row; row ++)
    {
        for(int col = 0; col < map_col; col ++)
        {
            if(row == player_row && col == player_col)
            {
                putchar(PLAYER);
            }
            else if(box_map[row][col] == Box)
            {
                putchar(BOX);
            }
            else
            {
                switch(game_map[row][col])
                {
                case Blank:
                    putchar(BLANK);
                    break;
                case Wall:
                    putchar(WALL);
                    break;
                case Road:
                    putchar(ROAD);
                    break;
                case Box:
                    putchar(BOX);
                    break;
                case Target:
                    putchar(TARGET);
                    break;
                default:
                    putchar(UNKNOWN);
                    break;
                }
            }
            putchar(' ');
        }
        putchar('\n');
    }
    printf("Achieved: %d / %d\n", achieved_count, targets_count);
}
bool player_move(
    enum BlockType **game_map, enum BlockType **box_map, int map_row, int map_col,
    int *player_row, int *player_col, bool *game_end, int *achieved_count
)
{
    if(game_map == NULL || box_map == NULL || player_row == NULL || player_col == NULL || game_end == NULL || achieved_count == NULL)
    {
        fprintf(stderr, "Some of pointers are NULL when moving player.\n");
        return false;
    }
    else if(map_row <= 0 || map_col <= 0)
    {
        fprintf(stderr, "The map size is invalid. (map row = %d, map col = %d)\n", map_row, map_col);
        return false;
    }
    if(*player_row < 0)
    {
        *player_row = 0;
    }
    else if(*player_row >= map_row)
    {
        *player_row = map_row - 1;
    }
    if(*player_col < 0)
    {
        *player_col = 0;
    }
    else if(*player_col >= map_col)
    {
        *player_col = map_col - 1;
    }
    char ch;
    bool receiving = true;
    do
    {
        ch = _getch();
        if(ch == -32)
        {
            if((ch = _getch()) == EOF)
            {
                receiving = false;
                break;
            }
            switch(ch)
            {
            case 72:
                ch = 'w';
                break;
            case 77:
                ch = 'd';
                break;
            case 80:
                ch = 's';
                break;
            case 75:
                ch = 'a';
                break;
            default:
                break;
            }
        }
        if(ch >= 'A' && ch <= 'Z')
        {
            ch += 'a' - 'A';
        }
        switch(ch)
        {
        case 'q':
            *game_end = true;
            receiving = false;
            break;
        case 'w':
            if(*player_row >= 1)
            {
                if(*player_row >= 2 && box_map[*player_row - 1][*player_col] == Box)
                {
                    if(game_map[*player_row - 2][*player_col] == Road || game_map[*player_row - 2][*player_col] == Target)
                    {
                        if(game_map[*player_row - 2][*player_col] == Target)
                        {
                            (*achieved_count) ++;
                        }
                        if(game_map[*player_row - 1][*player_col] == Target)
                        {
                            (*achieved_count) --;
                        }
                        box_map[*player_row - 2][*player_col] = Box;
                        box_map[*player_row - 1][*player_col] = Road;
                        (*player_row) --;
                        receiving = false;
                    }
                }
                else if(game_map[*player_row - 1][*player_col] == Road || game_map[*player_row - 1][*player_col] == Target)
                {
                    (*player_row) --;
                    receiving = false;
                }
            }
            break;
        case 'd':
            if(*player_col <= map_col - 2)
            {
                if(*player_col <= map_col - 3 && box_map[*player_row][*player_col + 1] == Box)
                {
                    if(game_map[*player_row][*player_col + 2] == Road || game_map[*player_row][*player_col + 2] == Target)
                    {
                        if(game_map[*player_row][*player_col + 2] == Target)
                        {
                            (*achieved_count) ++;
                        }
                        if(game_map[*player_row][*player_col + 1] == Target)
                        {
                            (*achieved_count) --;
                        }
                        box_map[*player_row][*player_col + 2] = Box;
                        box_map[*player_row][*player_col + 1] = Road;
                        (*player_col) ++;
                        receiving = false;
                    }
                }
                else if(game_map[*player_row][*player_col + 1] == Road || game_map[*player_row][*player_col + 1] == Target)
                {
                    (*player_col) ++;
                    receiving = false;
                }
            }
            break;
        case 's':
            if(*player_row <= map_row - 2)
            {
                if(*player_row <= map_row - 3 && box_map[*player_row + 1][*player_col] == Box)
                {
                    if(game_map[*player_row + 2][*player_col] == Road || game_map[*player_row + 2][*player_col] == Target)
                    {
                        if(game_map[*player_row + 2][*player_col] == Target)
                        {
                            (*achieved_count) ++;
                        }
                        if(game_map[*player_row + 1][*player_col] == Target)
                        {
                            (*achieved_count) --;
                        }
                        box_map[*player_row + 2][*player_col] = Box;
                        box_map[*player_row + 1][*player_col] = Road;
                        (*player_row) ++;
                        receiving = false;
                    }
                }
                else if(game_map[*player_row + 1][*player_col] == Road || game_map[*player_row + 1][*player_col] == Target)
                {
                    (*player_row) ++;
                    receiving = false;
                }
            }
            break;
        case 'a':
            if(*player_col >= 1)
            {
                if(*player_col >= 2 && box_map[*player_row][*player_col - 1] == Box)
                {
                    if(game_map[*player_row][*player_col - 2] == Road || game_map[*player_row][*player_col - 2] == Target)
                    {
                        if(game_map[*player_row][*player_col - 2] == Target)
                        {
                            (*achieved_count) ++;
                        }
                        if(game_map[*player_row][*player_col - 1] == Target)
                        {
                            (*achieved_count) --;
                        }
                        box_map[*player_row][*player_col - 2] = Box;
                        box_map[*player_row][*player_col - 1] = Road;
                        (*player_col) --;
                        receiving = false;
                    }
                }
                else if(game_map[*player_row][*player_col - 1] == Road || game_map[*player_row][*player_col - 1] == Target)
                {
                    (*player_col) --;
                    receiving = false;
                }
            }
            break;
        default:
            break;
        }
    } while(*game_end == false && receiving);
    if(ch == EOF)
    {
        *game_end = true;
    }
    return true;
}

void free_map(enum BlockType ***game_map, enum BlockType ***box_map, int map_row)
{
    if(game_map != NULL && *game_map != NULL)
    {
        for(int row = 0; row < map_row; row ++)
        {
            if((*game_map)[row] != NULL)
            {
                free((*game_map)[row]);
                (*game_map)[row] = NULL;
            }
        }
        free(*game_map);
        *game_map = NULL;
    }
    if(box_map != NULL && *box_map != NULL)
    {
        for(int row = 0; row < map_row; row ++)
        {
            if((*box_map)[row] != NULL)
            {
                free((*box_map)[row]);
                (*box_map)[row] = NULL;
            }
        }
        free(*box_map);
        *box_map = NULL;
    }
}
