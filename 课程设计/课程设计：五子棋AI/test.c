#include "test.h"

#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>

#include "data_structure.h"
#include "evaluate.h"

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
        Line *line = seek_chess_line(map, row, col, d, checked);
        printf("Direction %d: %d\n", d, line->pos_count);
        free_line_object(&line);
    }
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
    test_cleanup(&map, &checked);
}
