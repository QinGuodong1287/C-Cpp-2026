#ifndef _TREE_H_
#define _TREE_H_

#include <stdbool.h>

#include "data_structure.h"

#define MAX_SEARCH_DEPTH 6

bool search_decision_node_children(DecisionNode *node, Position *decision, int *final_score);
bool search_decision_node_children_sub(DecisionNode *node, int depth, Map map, Position *decision, int *score); // Internal function, do not call it except search_decision_node_children().
bool find_or_create_decision(DecisionNode *node, int selected_row, int selected_col, Chess opponent_chess, Position *decision);
bool switch_to_decision_child_node(DecisionNode **current, int row, int col);

#endif