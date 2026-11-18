#ifndef _GAME_MAP_H_
#define _GAME_MAP_H_

#include <stdbool.h>

#define WIDTH 18
#define HEIGHT 18

#define UP 0
#define DOWN 1
#define LEFT 2
#define RIGHT 3

#define UP_WALL_BIT 0x1
#define DOWN_WALL_BIT 0x2
#define LEFT_WALL_BIT 0x4
#define RIGHT_WALL_BIT 0x8
#define ALL_WALL_BIT (UP_WALL_BIT | DOWN_WALL_BIT | LEFT_WALL_BIT | RIGHT_WALL_BIT)

enum BlockType { Blank, Road, Wall };

struct Block
{
    enum BlockType type;
    unsigned char wall_bits; // bit 0: up, bit 1: down, bit 2: left, bit 3: right
};

struct PathNode
{
    unsigned int row;
    unsigned int col;
    struct PathNode *next;
};

bool init_map(unsigned int *start_row, unsigned int *start_col, unsigned int *target_row, unsigned int *target_col);
void print_map(unsigned int player_row, unsigned int player_col, unsigned int start_row, unsigned int start_col,
    unsigned int target_row, unsigned int target_col);
void player_move(unsigned int *player_row, unsigned int *player_col, bool *game_end);

#endif