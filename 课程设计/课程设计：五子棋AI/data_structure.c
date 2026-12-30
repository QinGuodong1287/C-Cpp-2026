#include "data_structure.h"

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "io_functions.h"

int directions_mask(int row, int col)
{
    int mask = 0;
    if(row <= 0)
    {
        mask |= (1 << Direction_N);
        mask |= (1 << Direction_NE);
        mask |= (1 << Direction_NW);
    }
    if(row >= MAP_ROWS - 1)
    {
        mask |= (1 << Direction_S);
        mask |= (1 << Direction_SE);
        mask |= (1 << Direction_SW);
    }
    if(col <= 0)
    {
        mask |= (1 << Direction_W);
        mask |= (1 << Direction_NW);
        mask |= (1 << Direction_SW);
    }
    if(col >= MAP_COLS - 1)
    {
        mask |= (1 << Direction_E);
        mask |= (1 << Direction_NE);
        mask |= (1 << Direction_SE);
    }
    return mask;
}

Line *new_line_object()
{
    Line *line = (Line *)malloc(sizeof(Line));
    if(line == NULL)
    {
        return NULL;
    }
    init_line_object(line);
    return line;
}

void init_line_object(Line *line)
{
    line->blocks_count = 0;
    line->direction = Direction_MAX;
    for(unsigned int i = 0; i < 5; i ++)
    {
        line->positions[i].row = -1;
        line->positions[i].col = -1;
        line->blocks[i] = NULL;
    }
    line->next = NULL;
    line->chain = NULL;
}

void free_line_object(Line **line)
{
    if(line == NULL || *line == NULL)
    {
        return;
    }
    for(unsigned int i = 0; i < 5; i ++)
    {
        if((*line)->blocks[i] == NULL)
        {
            continue;
        }
        Block *block = (*line)->blocks[i];
        for(unsigned int j = 0; j < 4; j ++)
        {
            if(block->lines[j] == *line)
            {
                block->lines[j] = NULL;
                break;
            }
        }
        (*line)->blocks[i] = NULL;
    }
    free(*line);
    *line = NULL;
}

void append_block_to_line(Line *line, int row, int col, Block *block)
{
    if(line->blocks_count >= 5)
    {
        line->blocks_count = 5;
        return;
    }
    line->positions[line->blocks_count].row = row;
    line->positions[line->blocks_count].col = col;
    line->blocks[line->blocks_count] = block;
    unsigned int old_blocks_count = line->blocks_count ++;
    LinesChain *chain = line->chain;
    if(chain == NULL)
    {
        return;
    }
    if(chain->lines_counter[old_blocks_count] > 0)
    {
        chain->lines_counter[old_blocks_count] --;
    }
    chain->lines_counter[line->blocks_count] ++;
}

void pop_block_from_line(Line *line, int *row, int *col, Block **block)
{
    Position last_position = {-1, -1};
    Block *last_block = NULL;
    if(line->blocks_count == 0)
    {
        return;
    }
    unsigned int old_pos_count = line->blocks_count --;
    LinesChain *chain = line->chain;
    if(chain == NULL)
    {
        return;
    }
    if(chain->lines_counter[old_pos_count] > 0)
    {
        chain->lines_counter[old_pos_count] --;
    }
    last_position = line->positions[line->blocks_count];
    last_block = line->blocks[line->blocks_count];
    chain->lines_counter[line->blocks_count] ++;
    if(row != NULL)
    {
        *row = last_position.row;
    }
    if(col != NULL)
    {
        *col = last_position.col;
    }
    if(block != NULL)
    {
        *block = last_block;
    }
}

void init_lines_chain(LinesChain *head)
{
    if(head == NULL)
    {
        return;
    }
    init_line_object(&(head->head));
    head->tail = &(head->head);
    for(unsigned int i = 0; i <= 5; i ++)
    {
        head->lines_counter[i] = 0;
    }
}

void append_line_to_chain(LinesChain *head, Line *line)
{
    if(head == NULL || line == NULL)
    {
        return;
    }
    /*
    Line *tail = &(head->head);
    while(tail->next != NULL)
    {
        tail = tail->next;
    }
    tail->next = line;
    */
    head->tail->next = line;
    head->tail = line;
    // head->lines_counter[line->pos_count] ++;
    head->lines_counter[line->blocks_count] ++;
    line->chain = head;
}

void pop_line_from_chain(LinesChain *head, Line *line)
{
    if(head == NULL || line == NULL)
    {
        return;
    }
    Line *prev = &(head->head);
    while(prev->next != NULL)
    {
        if(prev->next == line)
        {
            break;
        }
        prev = prev->next;
    }
    if(prev->next == NULL)
    {
        return;
    }
    prev->next = line->next;
    line->next = NULL;
    line->chain = NULL;
    if(head->tail == line)
    {
        head->tail = prev;
    }
    /*
    if(head->lines_counter[line->pos_count] > 0)
    {
        head->lines_counter[line->pos_count] --;
    }
    */
    if(head->lines_counter[line->blocks_count] > 0)
    {
        head->lines_counter[line->blocks_count] --;
    }
}

void clear_lines_chain(LinesChain *head)
{
    if(head == NULL)
    {
        return;
    }
    head->tail = &(head->head);
    for(unsigned int i = 0; i <= 5; i ++)
    {
        head->lines_counter[i] = 0;
    }
    while(head->head.next != NULL)
    {
        Line *current = head->head.next;
        head->head.next = current->next;
        free_line_object(&current);
    }
}

void init_block(Block *block, Chess chess)
{
    block->chess = chess;
    for(unsigned int i = 0; i < 4; i ++)
    {
        block->lines[i] = NULL;
    }
}

MapPtr new_map()
{
    MapPtr map = (MapPtr)malloc(sizeof(Map));
    if(map == NULL)
    {
        return NULL;
    }
    for(int row = 0; row < MAP_ROWS; row ++)
    {
        for(int col = 0; col < MAP_COLS; col ++)
        {
            init_block(&map[row][col], Blank);
        }
    }
    return map;
}

void free_map(MapPtr *map)
{
    if(map == NULL || *map == NULL)
    {
        return;
    }
    free(*map);
    *map = NULL;
}

void print_block_scores(DecisionNode *node)
{
    if(node == NULL)
    {
        return;
    }
    printf("-> (switch to) %d %d | %d\n", node->new_position.row, node->new_position.col, node->new_chess);
    for(int row = 0; row < MAP_ROWS; row ++)
    {
        for(int col = 0; col < MAP_COLS; col ++)
        {
            printf("%d\t", node->block_scores[row][col]);
        }
        putchar('\n');
    }
    putchar('\n');
#ifndef DISABLE_OUTPUT_FLUSH
    fflush(stdout);
#endif
}

DecisionNode *new_decision_node_ex(DecisionNode *parent, unsigned int *child_index)
{
    DecisionNode *new_node = (DecisionNode *)malloc(sizeof(DecisionNode));
    if(new_node == NULL)
    {
        return NULL;
    }
    init_decision_node_ex(new_node, parent, child_index);
    return new_node;
}

void init_decision_node_ex(DecisionNode *node, DecisionNode *parent, unsigned int *child_index)
{
    if(node == NULL)
    {
        return;
    }
    // node->parent = parent;
    node->new_position.row = -1;
    node->new_position.col = -1;
    node->new_chess = Blank;
    /*
    for(int row = 0; row < MAP_ROWS; row ++)
    {
        for(int col = 0; col < MAP_COLS; col ++)
        {
            init_block(&(node->map[row][col]), Blank);
        }
    }
    init_lines_chain(&(node->lines));
    */
    memset(node->block_scores, 0, BLOCK_SCORES_SIZE);
    node->block_scores_ready = false;
    node->children_count = DEFAULT_DECISIION_NODE_CHILDREN_COUNT;
    node->children = (DecisionNode **)malloc(node->children_count * sizeof(DecisionNode *));
    if(node->children != NULL)
    {
        memset(node->children, 0, node->children_count * sizeof(DecisionNode *));
    }
    if(parent != NULL)
    {
        add_decision_node_child_ex(parent, node, child_index);
    }
    else
    {
        node->parent = NULL;
    }
}

bool add_decision_node_child_ex(DecisionNode *node, DecisionNode *child, unsigned int *child_index)
{
    if(node == NULL || child == NULL)
    {
        return false;
    }
    unsigned int first_index = node->children_count;
    for(unsigned int i = 0; i < node->children_count; i ++)
    {
        if(node->children[i] == child)
        {
            if(child_index != NULL)
            {
                *child_index = i;
            }
            return true;
        }
        if(node->children[i] == NULL && first_index >= node->children_count)
        {
            first_index = i;
        }
    }
    child->parent = node;
    if(first_index < node->children_count)
    {
        node->children[first_index] = child;
        if(child_index != NULL)
        {
            *child_index = first_index;
        }
    }
    else
    {
        DecisionNode **new_children = (DecisionNode **)realloc(node->children, (node->children_count + 1) * sizeof(DecisionNode *));
        if(new_children == NULL)
        {
            uni_print_err("Cannnot allocate memory for new decision node.\n");
            return false;
        }
        new_children[node->children_count] = child;
        node->children = new_children;
        if(child_index != NULL)
        {
            *child_index = node->children_count;
        }
        node->children_count ++;
    }
    return true;
}

bool find_child_decision_node(DecisionNode *node, DecisionNode *child, bool *found, unsigned int *child_index)
{
    if(node == NULL || child == NULL)
    {
        return false;
    }
    bool exists = false;
    for(unsigned int i = 0; i < node->children_count; i ++)
    {
        if(node->children[i] == child)
        {
            exists = true;
            if(child_index != NULL)
            {
                *child_index = i;
            }
            break;
        }
    }
    if(found != NULL)
    {
        *found = exists;
    }
    return true;
}

// This function will drop the reference to the children nodes, be careful when using it!
void free_decision_node(DecisionNode **node)
{
    if(node == NULL || *node == NULL)
    {
        return;
    }
    DecisionNode *target_node = *node;
    for(unsigned int i = 0; i < target_node->children_count; i ++)
    {
        if(target_node->children[i] == NULL)
        {
            continue;
        }
        target_node->children[i]->parent = NULL;
    }
    target_node->children_count = 0;
    if(target_node->children != NULL)
    {
        free(target_node->children);
        target_node->children = NULL;
    }
    DecisionNode *parent = target_node->parent;
    if(parent != NULL)
    {
        for(unsigned int i = 0; i < parent->children_count; i ++)
        {
            if(parent->children[i] == target_node)
            {
                parent->children[i] = NULL;
                break;
            }
        }
    }
    // clear_lines_chain(&(target_node->lines));
    parent = NULL;
    target_node->parent = NULL;
    free(target_node);
    target_node = NULL;
    *node = NULL;
}

void clear_decision_nodes(DecisionNode **root)
{
    if(root == NULL || *root == NULL)
    {
        return;
    }
    for(unsigned int i = 0; i < (*root)->children_count; i ++)
    {
        clear_decision_nodes(&((*root)->children[i]));
    }
    free_decision_node(root);
}

DecisionNode *create_child_node(DecisionNode *parent, int new_row, int new_col, Chess new_chess)
{
    DecisionNode *child = new_decision_node(parent);
    if(child == NULL)
    {
        uni_print_err("Cannnot allocate memory for new child decision node.\n");
        return NULL;
    }
    child->new_position.row = new_row;
    child->new_position.col = new_col;
    child->new_chess = new_chess;
    int new_chess_id;
    if(new_chess == Black)
    {
        new_chess_id = -1;
    }
    else if(new_chess == White)
    {
        new_chess_id = -2;
    }
    else
    {
        new_chess_id = 0;
    }
    if(parent != NULL)
    {
        /*
        for(int row = 0; row < MAP_ROWS; row ++)
        {
            for(int col = 0; col < MAP_COLS; col ++)
            {
                init_block(&(new_child->map[row][col]), node->map[row][col].chess);
            }
        }
        new_child->map[selected_row][selected_col].chess = opponent_chess;
        */
        // Don't use memcpy() here, because it can add the parent node's block scores to the child's.
        // memcpy(new_child->block_scores, node->block_scores, BLOCK_SCORES_SIZE);
        for(int row = 0; row < MAP_ROWS; row ++)
        {
            for(int col = 0; col < MAP_COLS; col ++)
            {
                child->block_scores[row][col] = parent->block_scores[row][col] < 0 ? parent->block_scores[row][col] : 0;
            }
        }
    }
    else
    {
        memset(child->block_scores, 0, BLOCK_SCORES_SIZE);
    }
    child->block_scores[new_row][new_col] = new_chess_id;
    return child;
}
