#include "tree.h"

#include <stdio.h>
#include <stdbool.h>

#include "data_structure.h"
#include "evaluate.h"
#include "random.h"

bool search_decision_node_children(DecisionNode *node, Position *decision, int *final_score)
{
    return search_decision_node_children_sub(node, 1, decision, final_score);
}

bool search_decision_node_children_sub(DecisionNode *node, int depth, Position *decision, int *score)
{
    if(node == NULL)
    {
        return false;
    }
    if(depth > MAX_SEARCH_DEPTH)
    {
        return true;
    }
    Position target_positions[DEFAULT_DECISIION_NODE_CHILDREN_COUNT] = {{-1, -1}};
    int children_scores[DEFAULT_DECISIION_NODE_CHILDREN_COUNT] = {0};
    unsigned int i = 0;
    while(i < DEFAULT_DECISIION_NODE_CHILDREN_COUNT)
    {
        target_positions[i] = random_position();
        if(node->map[target_positions[i].row][target_positions[i].col].chess != Blank)
        {
            continue;
        }
        unsigned int j = 0;
        for(; j < i; j ++)
        {
            if(positions_equal(target_positions[i], target_positions[j]))
            {
                break;
            }
        }
        if(j >= i)
        {
            i ++;
        }
    }
    Chess new_chess = node->new_chess == Black ? White : Black;
    // Chess opponent_chess = new_chess == White ? Black : White;
    if(!node->block_scores_ready)
    {
        evaluate_map(node->map, new_chess, &(node->lines), node->block_scores);
        node->block_scores_ready = true;
    }
    int max_score = 0;
    bool max_score_updated = false;
    for(int row = 0; row < MAP_ROWS; row ++)
    {
        for(int col = 0; col < MAP_COLS; col ++)
        {
            if(node->block_scores[row][col] > max_score || (max_score_updated && node->block_scores[row][col] == max_score))
            {
                for(unsigned int i = 9; i > 0; i --)
                {
                    target_positions[i] = target_positions[i - 1];
                }
                target_positions[0].row = row;
                target_positions[0].col = col;
                max_score = node->block_scores[row][col];
                max_score_updated = true;
            }
        }
    }
    if(depth < MAX_SEARCH_DEPTH)
    {
        for(unsigned int i = 0; i < node->children_count; i ++)
        {
            DecisionNode *child = node->children[i];
            if(child == NULL)
            {
                child = new_decision_node(node);
                node->children[i] = child;
                if(child == NULL)
                {
                    fprintf(stderr, "Cannot allocate for decision tree nodes.\n");
                    fflush(stderr);
                    return false;
                }
                child->new_position = target_positions[i];
                child->new_chess = new_chess;
                for(int row = 0; row < MAP_ROWS; row ++)
                {
                    for(int col = 0; col < MAP_COLS; col ++)
                    {
                        init_block(&(child->map[row][col]), node->map[row][col].chess);
                    }
                }
                child->map[target_positions[i].row][target_positions[i].col].chess = new_chess;
            }
            if(!search_decision_node_children_sub(child, depth + 1, NULL, &children_scores[i]))
            {
                return false;
            }
        }
    }
    // Update the score.
    if(decision != NULL)
    {
        if(depth == 1)
        {
            unsigned int max_score_index = 0;
            int max_score = children_scores[0];
            for(unsigned int i = 1; i < DEFAULT_DECISIION_NODE_CHILDREN_COUNT; i ++)
            {
                if(children_scores[i] > max_score)
                {
                    max_score = children_scores[i];
                    max_score_index = i;
                }
            }
            if(score != NULL)
            {
                *score = max_score;
            }
            if(decision != NULL)
            {
                *decision = target_positions[max_score_index];
            }
        }
        else if(depth > 0)
        {
            unsigned int min_score_index = 0;
            int min_score = children_scores[0];
            for(unsigned int i = 1; i < DEFAULT_DECISIION_NODE_CHILDREN_COUNT; i ++)
            {
                if(children_scores[i] < min_score)
                {
                    min_score = children_scores[i];
                    min_score_index = i;
                }
            }
            if(depth % 2 == 1)
            {
                min_score += node->block_scores[node->new_position.row][node->new_position.col];
            }
            if(score != NULL)
            {
                *score = min_score;
            }
            if(decision != NULL)
            {
                *decision = target_positions[min_score_index];
            }
        }
    }
    return true;
}

bool find_or_create_decision(DecisionNode *node, int selected_row, int selected_col, Chess opponent_chess, Position *decision)
{
    if(node == NULL)
    {
        return false;
    }
    unsigned int found_node_index = 0;
    for(; found_node_index < node->children_count; found_node_index ++)
    {
        DecisionNode *child = node->children[found_node_index];
        if(child == NULL)
        {
            continue;
        }
        if(child->new_position.row == selected_row && child->new_position.col == selected_col)
        {
            break;
        }
    }
    if(found_node_index < node->children_count)
    {
        for(unsigned int i = 0; i < node->children_count; i ++)
        {
            if(i == found_node_index)
            {
                continue;
            }
            clear_decision_nodes(&(node->children[i]));
        }
        return search_decision_node_children(node->children[found_node_index], decision, NULL);
    }
    DecisionNode *new_child = new_decision_node(node);
    if(new_child == NULL)
    {
        fprintf(stderr, "Cannnot allocate memory for new decision node.\n");
        fflush(stderr);
        return false;
    }
    Chess my_chess = opponent_chess == Black ? White : Black;
    new_child->new_position.row = selected_row;
    new_child->new_position.col = selected_col;
    new_child->new_chess = opponent_chess;
    for(int row = 0; row < MAP_ROWS; row ++)
    {
        for(int col = 0; col < MAP_COLS; col ++)
        {
            init_block(&(new_child->map[row][col]), node->map[row][col].chess);
        }
    }
    new_child->map[selected_row][selected_col].chess = opponent_chess;
    for(unsigned int i = 0; i < node->children_count; i ++)
    {
        if(node->children[i] == new_child)
        {
            continue;
        }
        clear_decision_nodes(&(node->children[i]));
    }
    add_decision_node_child(node, new_child);
    return search_decision_node_children(new_child, decision, NULL);
}

// Need to free unreached nodes, or this program eats 2Gigabytes of RAM after once computing!
bool switch_to_decision_child_node(DecisionNode **current, int row, int col)
{
    if(current == NULL || *current == NULL)
    {
        return false;
    }
    DecisionNode *previous = *current;
    bool found = false;
    unsigned int final_i = (*current)->children_count;
    for(unsigned int i = 0; i < (*current)->children_count; i ++)
    {
        DecisionNode *child = (*current)->children[i];
        if(child == NULL)
        {
            continue;
        }
        if(child->new_position.row == row && child->new_position.col == col)
        {
            *current = child;
            final_i = i;
            found = true;
            break;
        }
    }
    if(found)
    {
        for(unsigned int i = 0; i < previous->children_count; i ++)
        {
            if(i == final_i)
            {
                continue;
            }
            clear_decision_nodes(&(previous->children[i]));
        }
        free_decision_node(&previous);
    }
    return true;
}
