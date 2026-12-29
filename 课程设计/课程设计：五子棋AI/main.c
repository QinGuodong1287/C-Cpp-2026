#define _CRT_SECURE_NO_WARNINGS

// #include <stdio.h>
#include <stdbool.h>
#include <string.h>

#include "data_structure.h"
#include "random.h"
// #include "evaluate.h"
#include "tree.h"
#include "io_functions.h"

#ifdef TEST_MODE
#include "test.h"
#endif

/* This program can use either pipe or standard input and output to communicate with the graphics user interface.
 * Now this program can use pipe only in Windows. On other platforms, it still use standard input and output.
 */

int main(int argc, const char *argv[])
{
    random_init();
#ifdef TEST_MODE
    return test_main();
#endif
    const char *input_pipe_name = NULL;
    const char *output_pipe_name = NULL;
    const char *error_pipe_name = NULL;
    for(int i = 0; i < argc; i ++)
    {
        if(strcmp(argv[i], "-input_pipe") == 0 && i < argc - 1 && input_pipe_name == NULL)
        {
            input_pipe_name = argv[i + 1];
        }
        else if(strcmp(argv[i], "-output_pipe") == 0 && i < argc - 1 && output_pipe_name == NULL)
        {
            output_pipe_name = argv[i + 1];
        }
        else if(strcmp(argv[i], "-error_pipe") == 0 && i < argc - 1 && error_pipe_name == NULL)
        {
            error_pipe_name = argv[i + 1];
        }
    }
    connect_pipe(input_pipe_name, output_pipe_name, error_pipe_name);
    DecisionNode *root = new_decision_node(NULL);
    if(root == NULL)
    {
        uni_print_err("Cannot create root decision node.\n");
        close_pipe();
        return 1;
    }
    char ch;
    int row, col;
    Chess my_chess;
    // Get to know what my chess is.
    // ch = getchar();
    uni_scanf("%c", &ch);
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
        uni_print_err("Invalid chess type: %c\n", ch);
        close_pipe();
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
        uni_printf("%d %d\n", decision.row, decision.col);
        switch_to_decision_child_node(&current, decision.row, decision.col);
    }
    else
    {
        uni_printf("OK\n");
    }
    while(running)
    {
        if(uni_scanf("%d%d", &row, &col) != 2)
        {
            uni_print_err("The core is shut down unexpectedly.\n");
            running = false;
            break;
        }
        else if(row == -1 || col == -1)
        {
            running = false;
            continue;
        }
        find_or_create_decision(current, row, col, opponent_chess, &decision);
        switch_to_decision_child_node(&current, row, col);
        uni_printf("%d %d\n", decision.row, decision.col);
        switch_to_decision_child_node(&current, decision.row, decision.col);
    }
    // clear_decision_nodes(&root);
    // current = NULL;
    clear_decision_nodes(&current); // The memory that current pointer points to is still used, so it needs to be free-ed.
    close_pipe();
    return 0;
}