#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdbool.h>

#include "system_interface.h"
#include "game_map.h"

int main()
{
    unsigned int start_row = 0, start_col = 0;
    unsigned int player_row = 0, player_col = 0;
    unsigned int target_row = 0, target_col = 0;
    bool game_end = false;
    printf("hello world!\n");
    srand((unsigned int)time(NULL));
    if(!init_map(&start_row, &start_col, &target_row, &target_col))
    {
        fprintf(stderr, "Initializing maze map failed.\n");
        return 1;
    }
    player_row = start_row;
    player_col = start_col;
    do
    {
        puts("Goal: Move the player (P) from start (S) to target (T).");
        print_map(player_row, player_col, start_row, start_col, target_row, target_col);
        player_move(&player_row, &player_col, &game_end);
        if(player_row == target_row && player_col == target_col)
        {
            clear_screen();
            puts("Goal: Move the player (P) from start (S) to target (T).");
            print_map(player_row, player_col, start_row, start_col, target_row, target_col);
            game_end = true;
            printf("\nYou're win!\n");
            break;
        }
        if(!game_end)
        {
            // system("cls");
            clear_screen();
        }
    } while(!game_end);
    return 0;
}