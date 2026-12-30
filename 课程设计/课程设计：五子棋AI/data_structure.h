#ifndef _DATA_STRUCTURE_H_
#define _DATA_STRUCTURE_H_

#include <stdlib.h>
#include <stdbool.h>

typedef enum Chess
{
    Blank,
    Black,
    White
} Chess;

#define opponent_chess(opponent) (opponent == Black ? White : Black)

typedef struct Position
{
    int row;
    int col;
} Position;

#define positions_equal(position1, position2) (position1.row == position2.row && position1.col == position2.col)

typedef enum Direction
{
    Direction_N,
    Direction_NE,
    Direction_E,
    Direction_SE,
    Direction_S,
    Direction_SW,
    Direction_W,
    Direction_NW,
    Direction_MAX
} Direction;

struct LinesChain;
struct Block;

typedef struct Line
{
    Position positions[5];
    struct Block *blocks[5];
    // unsigned int pos_count;
    unsigned int blocks_count;
    Direction direction; // We can guarantee that the direction follow that increases column number. (N, NE, E, SE)
    struct Line *next; // NOTICE: We can build a double-linked list, but I'm lazy. Say sorry to you for that.
    struct LinesChain *chain;
} Line;

Line *new_line_object();
void init_line_object(Line *line);
void free_line_object(Line **line);
void append_block_to_line(Line *line, int row, int col, struct Block *block);
void pop_block_from_line(Line *line, int *row, int *col, struct Block **block);

typedef struct LinesChain
{
    struct Line head;
    struct Line *tail;
    unsigned int lines_counter[6];
} LinesChain;

void init_lines_chain(LinesChain *head);
void append_line_to_chain(LinesChain *head, Line *line);
void pop_line_from_chain(LinesChain *head, Line *line);
void clear_lines_chain(LinesChain *head);

typedef struct Block
{
    Chess chess;
    Line *lines[4];
} Block;

void init_block(Block *block, Chess chess);

#define MAP_ROWS 15
#define MAP_COLS 15

#define position_is_valid(position) (position.row >= 0 && position.row < MAP_ROWS && position.col >= 0 && position.col < MAP_COLS)
#define row_col_is_valid(row, col) (row >= 0 && row < MAP_ROWS && col >= 0 && col < MAP_COLS)

typedef Block Map[MAP_ROWS][MAP_COLS];
typedef Block (*MapPtr)[MAP_COLS];

MapPtr new_map();
void free_map(MapPtr *map);

typedef int BlockScores[MAP_ROWS][MAP_COLS];
typedef int (*BlockScoresPtr)[MAP_COLS];

#define BLOCK_SCORES_SIZE (MAP_ROWS * MAP_COLS * sizeof(int))

#define new_block_scores() ((BlockScoresPtr)malloc(BLOCK_SCORES_SIZE))

/* NOTICE: For purpose of saving memory, we can remove member "map" and "lines" from type DecisionNode.
 * We can even only use block_scores to store the map.
 * Non-negative number indicates the score of the block, and negative number indeicated the chess.
 * For negative number, odd number indicates black chess, and even number indicates white chess.*/
typedef struct DecisionNode
{
    struct DecisionNode *parent;
    Position new_position;
    Chess new_chess;
    // Map map;
    // LinesChain lines;
    BlockScores block_scores;
    bool block_scores_ready;
    unsigned int children_count;
    struct DecisionNode **children;
} DecisionNode;

#define DEFAULT_DECISIION_NODE_CHILDREN_COUNT 10

DecisionNode *new_decision_node_ex(DecisionNode *parent, unsigned int *child_index);
#define new_decision_node(parent) new_decision_node_ex(parent, NULL)
void init_decision_node_ex(DecisionNode *node, DecisionNode *parent, unsigned int *child_index);
#define init_decision_node(node, parent) init_decision_node_ex(node, parent, NULL)
bool add_decision_node_child_ex(DecisionNode *node, DecisionNode *child, unsigned int *child_index);
#define add_decision_node_child(node, child) add_decision_node_child_ex(node, child, NULL)
bool find_child_decision_node(DecisionNode *node, DecisionNode *child, bool *found, unsigned int *child_index);
void free_decision_node(DecisionNode **node);
void clear_decision_nodes(DecisionNode **root);
DecisionNode *create_child_node(DecisionNode *parent, int new_row, int new_col, Chess new_chess);

int directions_mask(int row, int col); // Bit 0 refers to directions can be reached, 1 refers to those cannot be reached.
void print_block_scores(DecisionNode *node);

#endif