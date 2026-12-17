#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdbool.h>

#include "data_structure.h"
#include "random.h"
// #include "evaluate.h"
#include "tree.h"

#ifdef TEST_MODE
#include "test.h"
#endif

/*This program use standard input and output to communicate with the graphics user interface.*/

int main()
{
    random_init();
#ifdef TEST_MODE
    return test_main();
#endif
    DecisionNode *root = new_decision_node(NULL);
    if(root == NULL)
    {
        fprintf(stderr, "Cannot create root decision node.\n");
        fflush(stderr);
        return 1;
    }
    char ch;
    int row, col;
    Chess my_chess;
    // Get to know what my chess is.
    ch = getchar();
    if(ch == 'B')
    {
        my_chess = Black;
    }
    else if(ch == 'W')
    {
        my_chess = White;
    }
    else
    {
        fprintf(stderr, "Invalid chess type: %c\n", ch);
        fflush(stderr);
        return 1;
    }
    Chess opponent_chess = my_chess == White ? Black : White;
    bool running = true;
    // bool my_turn = (my_chess == Black);
    DecisionNode *current = root;
    root = NULL; // root will be free-ed.
    Position decision = {-1, -1};
    if(my_chess == Black) // I go first.
    {
        search_decision_node_children(current, &decision, NULL);
        printf("%d %d\n", decision.row, decision.col);
        fflush(stdout);
        switch_to_decision_child_node(&current, decision.row, decision.col);
    }
    while(running)
    {
        if(scanf("%d%d", &row, &col) != 2 || (row == -1 || col == -1))
        {
            fprintf(stderr, "The core is shut down.\n");
            fflush(stderr);
            running = false;
            break;
        }
        find_or_create_decision(current, row, col, opponent_chess, &decision);
        switch_to_decision_child_node(&current, row, col);
        printf("%d %d\n", decision.row, decision.col);
        fflush(stdout);
        switch_to_decision_child_node(&current, decision.row, decision.col);
    }
    current = NULL;
    // clear_decision_nodes(&root);
    return 0;
}