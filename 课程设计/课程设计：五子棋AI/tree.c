#include "tree.h"

#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

#include "data_structure.h"
#include "evaluate.h"
#include "random.h"
#include "io_functions.h"

bool search_decision_node_children(DecisionNode *node, Position *decision, int *final_score)
{
    MapPtr map = new_map();
    if(map == NULL)
    {
        uni_print_err("search_decision_node_children(): Cannot allocate memory for map.\n");
        return false;
    }
    // Build up the map.
    for(int row = 0; row < MAP_ROWS; row ++)
    {
        for(int col = 0; col < MAP_COLS; col ++)
        {
            Chess chess;
            int block_score = node->block_scores[row][col];
            if(block_score < 0)
            {
                chess = block_score % 2 != 0 ? Black : White;
            }
            else
            {
                chess = Blank;
            }
            init_block(&map[row][col], chess);
        }
    }
    bool result = search_decision_node_children_sub(node, 1, map, decision, final_score);
    free_map(&map);
    return result;
}

bool search_decision_node_children_sub(DecisionNode *node, int depth, Map map, Position *decision, int *score)
{
    if(node == NULL)
    {
        uni_print_err("node is NULL.\n");
        return false;
    }
    if(depth > MAX_SEARCH_DEPTH)
    {
        return true;
    }
    else if(depth <= 0)
    {
        uni_print_err("search_decision_node_children_sub(): depth must be a positive integer.\n");
        return false;
    }
    unsigned int children_count = node->children_count;
    Position *target_positions = (Position *)malloc(children_count * sizeof(Position));
    if(target_positions == NULL)
    {
        uni_print_err("Cannot allocate memory for target positions.\n");
        return false;
    }
    int *children_scores = (int *)malloc(children_count * sizeof(int)); // `children_scores` is lined up to `target_positions`.
    if(children_scores == NULL)
    {
        free(target_positions);
        target_positions = NULL;
        uni_print_err("Cannot allocate memory for scores of children nodes.\n");
        return false;
    }
    memset(children_scores, 0, children_count * sizeof(int));
    unsigned int i = 0;
    while(i < children_count)
    {
        target_positions[i] = random_position();
        if(map[target_positions[i].row][target_positions[i].col].chess != Blank)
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
    // Chess new_chess = node->new_chess == Black ? White : Black;
    Chess new_chess = opponent_chess(node->new_chess);
    // Chess opponent_chess = new_chess == White ? Black : White;
    if(!node->block_scores_ready)
    {
        // evaluate_map(node->map, new_chess, NULL, node->block_scores);
        // We won't use the map inside the node.
        evaluate_map(map, new_chess, NULL, node->block_scores);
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
                if(children_count > 1)
                {
                    for(unsigned int i = children_count - 1; i > 0; i --)
                    {
                        target_positions[i] = target_positions[i - 1];
                    }
                }
                target_positions[0].row = row;
                target_positions[0].col = col;
                max_score = node->block_scores[row][col];
                max_score_updated = true;
            }
        }
    }
    unsigned int *child_indexes = NULL;
    if(depth < MAX_SEARCH_DEPTH)
    {
        bool *position_exists = (bool *)malloc(children_count * sizeof(bool));
        child_indexes = (unsigned int *)malloc(children_count * sizeof(unsigned int));
        if(position_exists == NULL)
        {
            uni_print_err("search_decision_node_children_sub(): Cannot allocate memory for existing states and child indexes of target positions.\n");
            goto failure_cleanup;
        }
        memset(position_exists, 0, children_count * sizeof(bool));
        memset(child_indexes, 0, children_count * sizeof(unsigned int));
        DecisionNode *child;
        bool search_result;
        // Handle existing child nodes.
        for(unsigned int i = 0; i < children_count; i ++)
        {
            child = node->children[i];
            if(child == NULL)
            {
                continue;
            }
            for(unsigned int j = 0; j < children_count; j ++)
            {
                if(positions_equal(target_positions[j], child->new_position))
                {
                    position_exists[j] = true;
                    child_indexes[j] = i;
                    break;
                }
            }
            // Passing through the computed node, don't forget update the map!
            map[child->new_position.row][child->new_position.col].chess = child->new_chess;
            search_result = search_decision_node_children_sub(child, depth + 1, map, NULL, &children_scores[i]);
            map[child->new_position.row][child->new_position.col].chess = Blank;
            if(!search_result)
            {
                goto search_children_failure_cleanup;
            }
        }
        // Handle not existing child nodes.
        for(unsigned int i = 0; i < children_count; i ++)
        {
            if(position_exists[i])
            {
                continue;
            }
            if(map[target_positions[i].row][target_positions[i].col].chess != Blank)
            {
                continue;
            }
            child = new_decision_node_ex(node, &child_indexes[i]);
            if(child == NULL)
            {
                uni_print_err("Cannot allocate for decision tree nodes.\n");
                goto search_children_failure_cleanup;
            }
            child->new_position = target_positions[i];
            child->new_chess = new_chess;
            /*
            for(int row = 0; row < MAP_ROWS; row ++)
            {
                for(int col = 0; col < MAP_COLS; col ++)
                {
                    init_block(&(child->map[row][col]), node->map[row][col].chess);
                }
            }
            child->map[target_positions[i].row][target_positions[i].col].chess = new_chess;
            */
            map[target_positions[i].row][target_positions[i].col].chess = new_chess;
            search_result = search_decision_node_children_sub(child, depth + 1, map, NULL, &children_scores[i]);
            map[target_positions[i].row][target_positions[i].col].chess = Blank;
            if(!search_result)
            {
                goto search_children_failure_cleanup;
            }
            position_exists[i] = true;
        }
        if(false)
        {
search_children_failure_cleanup:
            free(position_exists);
            position_exists = NULL;
            free(child_indexes);
            child_indexes = NULL;
            goto failure_cleanup;
        }
        free(position_exists);
        position_exists = NULL;
    }
    else
    {
        // The last depth
        for(unsigned int i = 0; i < children_count; i ++)
        {
            children_scores[i] = node->block_scores[target_positions[i].row][target_positions[i].col];
        }
    }
    // Update the score.
    if(depth % 2 == 1) // My turn finished
    {
        unsigned int max_score_index = 0;
        int max_score = children_scores[0];
        for(unsigned int i = 1; i < node->children_count; i ++)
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
    else // Opponent turn finished
    {
        if(child_indexes != NULL)
        {
            for(unsigned int i = 0; i < children_count; i ++)
            {
                DecisionNode *child = node->children[child_indexes[i]];
                if(child == NULL)
                {
                    continue;
                }
                children_scores[i] += node->block_scores[child->new_position.row][child->new_position.col];
            }
        }
        unsigned int min_score_index = 0;
        int min_score = children_scores[0];
        for(unsigned int i = 1; i < node->children_count; i ++)
        {
            if(children_scores[i] < min_score)
            {
                min_score = children_scores[i];
                min_score_index = i;
            }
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
    if(child_indexes != NULL)
    {
        free(child_indexes);
        child_indexes = NULL;
    }
    free(target_positions);
    target_positions = NULL;
    free(children_scores);
    children_scores = NULL;
    return true;
failure_cleanup:
    if(child_indexes != NULL)
    {
        free(child_indexes);
        child_indexes = NULL;
    }
    free(target_positions);
    target_positions = NULL;
    free(children_scores);
    children_scores = NULL;
    return false;
}

bool find_or_create_decision(DecisionNode *node, int selected_row, int selected_col, Chess opponent_chess, Position *decision)
{
    if(node == NULL)
    {
        return false;
    }
    unsigned int children_count = node->children_count;
    unsigned int found_node_index = 0;
    for(; found_node_index < children_count; found_node_index ++)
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
    if(found_node_index < children_count)
    {
        for(unsigned int i = 0; i < children_count; i ++)
        {
            if(i == found_node_index)
            {
                continue;
            }
            clear_decision_nodes(&(node->children[i]));
        }
        return search_decision_node_children(node->children[found_node_index], decision, NULL);
    }
    DecisionNode *new_child = create_child_node(node, selected_row, selected_col, opponent_chess);
    if(new_child == NULL)
    {
        return false;
    }
    bool new_child_exists = false;
    for(unsigned int i = 0; i < children_count; i ++)
    {
        if(node->children[i] == new_child)
        {
            new_child_exists = true;
            continue;
        }
        clear_decision_nodes(&(node->children[i]));
    }
    if(!new_child_exists)
    {
        add_decision_node_child(node, new_child); // Avoid double-free.
    }
    return search_decision_node_children(new_child, decision, NULL);
}

// Need to free unreached nodes, or this program eats 2Gigabytes of RAM after once computing!
bool switch_to_decision_child_node(DecisionNode **current, int row, int col)
{
    if(current == NULL || *current == NULL)
    {
        return false;
    }
    // uni_fprintf(stdout, "About to find position: (%d, %d)\n", row, col);
    DecisionNode *previous = *current;
    DecisionNode *child;
    bool found = false;
    unsigned int final_i = (*current)->children_count;
    for(unsigned int i = 0; i < (*current)->children_count; i ++)
    {
        child = (*current)->children[i];
        if(child == NULL)
        {
            continue;
        }
        // uni_fprintf(stdout, "Processing the position: (%d, %d)\n", child->new_position.row, child->new_position.col);
        if(child->new_position.row == row && child->new_position.col == col)
        {
            // print_block_scores(child);
            *current = child;
            final_i = i;
            found = true;
            break;
        }
    }
    if(!found)
    {
        // We should handle the situation that expected child node does not exists here.
        child = create_child_node(NULL, row, col, opponent_chess(previous->new_chess));
        if(child == NULL)
        {
            return false;
        }
        *current = child;
        for(unsigned int i = 0; i < previous->children_count; i ++)
        {
            if(previous->children[i] == child)
            {
                final_i = i;
                break;
            }
        }
        // uni_fprintf(stdout, "\n");
    }
    for(unsigned int i = 0; i < previous->children_count; i ++)
    {
        if(i == final_i)
        {
            continue;
        }
        clear_decision_nodes(&(previous->children[i]));
    }
    free_decision_node(&previous);
    return true;
}
