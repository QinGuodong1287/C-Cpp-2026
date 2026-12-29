#include "test.h"

#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>

#include "data_structure.h"
#include "evaluate.h"
#include "tree.h"

int test_main()
{
    // test_seek_chess_line();
    // test_evaluate_single_block();
    // test_new_and_free_decision_node();
    // test_create_and_clear_decision_tree();
    // test_build_decision_tree();
    test_switch_decision_node();
    return 0;
}

void prepare_for_test(MapPtr *_map, MapPtr *_checked, int *_row, int *_col, char *_ch)
{
    MapPtr map = new_map();
    MapPtr checked = new_map();
    *_map = map;
    *_checked = checked;
    char c;
    puts("Map:");
    for(int row = 0; row < MAP_ROWS; row ++)
    {
        for(int col = 0; col < MAP_COLS; col ++)
        {
            c = getchar();
            switch(c)
            {
            case '\n':
                col --;
                break;
            case 'B':
                init_block(&map[row][col], Black);
                break;
            case 'W':
                init_block(&map[row][col], White);
                break;
            default:
                init_block(&map[row][col], Blank);
                break;
            }
            init_block(&checked[row][col], Blank);
        }
    }
    puts("000000000000000");
    for(int row = 0; row < MAP_ROWS; row ++)
    {
        for(int col = 0; col < MAP_COLS; col ++)
        {
            switch(map[row][col].chess)
            {
            case Black:
                putchar('B');
                break;
            case White:
                putchar('W');
                break;
            default:
                putchar(' ');
                break;
            }
        }
        putchar('\n');
    }
    int row, col;
    char ch;
    puts("Row, col, new chess:");
    scanf("%d%d", &row, &col);
    while((ch = getchar()) != EOF)
    {
        if(ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n')
        {
            break;
        }
    }
    *_row = row;
    *_col = col;
    *_ch = ch;
    printf("(%d, %d)\n", row, col);
    fflush(stdout);
}

void test_cleanup(MapPtr *_map, MapPtr *_checked)
{
    free(*_map);
    *_map = NULL;
    free(*_checked);
    *_checked = NULL;
}

void test_seek_chess_line()
{
    MapPtr map, checked;
    int row, col;
    char c;
    prepare_for_test(&map, &checked, &row, &col, &c);
    for(Direction d = Direction_N; d < Direction_MAX; d ++)
    {
        // Line *line = seek_chess_line(map, row, col, d, checked);
        Line *line = seek_chess_line(map, row, col, d);
        printf("Direction %d: %u\n", d, line->blocks_count);
        free_line_object(&line);
    }
    fflush(stdout);
    test_cleanup(&map, &checked);
}

void test_evaluate_single_block()
{
    MapPtr map, checked;
    int row, col;
    char c;
    prepare_for_test(&map, &checked, &row, &col, &c);
    Chess new_chess;
    switch(c)
    {
    case 'B':
        new_chess = Black;
        break;
    case 'W':
        new_chess = White;
        break;
    default:
        new_chess = Blank;
        break;
    }
    int score = evaluate_single_block(map, row, col, new_chess);
    printf("Score: %d\n", score);
    fflush(stdout);
    test_cleanup(&map, &checked);
}

void test_new_and_free_decision_node()
{
#ifdef _WIN32
    system("pause");
#endif
    for(unsigned int i = 0; i < 100000; i ++)
    {
        DecisionNode *node = new_decision_node(NULL);
        free_decision_node(&node);
    }
#ifdef _WIN32
    system("pause");
#endif
}

void test_create_and_clear_decision_tree()
{
#ifdef _WIN32
    system("pause");
#endif
    for(unsigned int i = 0; i < 1000; i ++)
    {
        DecisionNode *root = new_decision_node(NULL);
        DecisionNode *current = root;
        for(unsigned int j = 0; j < 1000; j ++)
        {
            DecisionNode *child = new_decision_node(current);
            add_decision_node_child(current, child);
            current = child;
        }
        current = NULL;
        clear_decision_nodes(&root);
        root = NULL;
    }
#ifdef _WIN32
    system("pause");
#endif
}

void test_build_decision_tree()
{
    DecisionNode *root = new_decision_node(NULL);
    search_decision_node_children(root, NULL, NULL);
    clear_decision_nodes(&root);
}

void test_switch_decision_node()
{
    DecisionNode *root = new_decision_node(NULL);
    Position decision = {-1, -1};
    find_or_create_decision(root, 3, 8, Black, &decision);
    DecisionNode *current = root;
    switch_to_decision_child_node(&current, 3, 8);
    switch_to_decision_child_node(&current, decision.row, decision.col);
    switch_to_decision_child_node(&current, 7, 3);
    switch_to_decision_child_node(&current, decision.row, decision.col);
    root = NULL;
    // clear_decision_nodes(&current);
    current = NULL;
}
