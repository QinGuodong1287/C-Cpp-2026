#include "data_structure.h"

#include <stdio.h>
#include <stdlib.h>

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
    line->pos_count = 0;
    line->direction = Direction_MAX;
    for(unsigned int i = 0; i < 5; i ++)
    {
        line->positions[i].row = -1;
        line->positions[i].col = -1;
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
    free(*line);
    *line = NULL;
}

void append_position_to_line(Line *line, int row, int col)
{
    if(line->pos_count >= 5)
    {
        line->pos_count = 5;
        return;
    }
    line->positions[line->pos_count].row = row;
    line->positions[line->pos_count].col = col;
    unsigned int old_pos_count = line->pos_count ++;
    LinesChain *chain = line->chain;
    if(chain == NULL)
    {
        return;
    }
    if(chain->lines_counter[old_pos_count] > 0)
    {
        chain->lines_counter[old_pos_count] --;
    }
    chain->lines_counter[line->pos_count] ++;
}

Position pop_position_from_line(Line *line)
{
    Position last_position = {-1, -1};
    if(line->pos_count == 0)
    {
        return last_position;
    }
    unsigned int old_pos_count = line->pos_count --;
    LinesChain *chain = line->chain;
    if(chain == NULL)
    {
        return;
    }
    if(chain->lines_counter[old_pos_count] > 0)
    {
        chain->lines_counter[old_pos_count] --;
    }
    last_position = line->positions[line->pos_count];
    chain->lines_counter[line->pos_count] ++;
    return last_position;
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
    head->lines_counter[line->pos_count] ++;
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
    if(head->lines_counter[line->pos_count] > 0)
    {
        head->lines_counter[line->pos_count] --;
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
    if(map == NULL)
    {
        return;
    }
    free(*map);
    *map = NULL;
}
