#include "base_functions.h"

adjust_pos_func adjustors[8] = {
    adjust_pos_N,
    adjust_pos_NE,
    adjust_pos_E,
    adjust_pos_SE,
    adjust_pos_S,
    adjust_pos_SW,
    adjust_pos_W,
    adjust_pos_NW
};

void adjust_pos_N(int *row, int *col)
{
    (*row) --;
}

void adjust_pos_NE(int *row, int *col)
{
    (*row) --;
    (*col) ++;
}

void adjust_pos_E(int *row, int *col)
{
    (*col) ++;
}

void adjust_pos_SE(int *row, int *col)
{
    (*row) ++;
    (*col) ++;
}

void adjust_pos_S(int *row, int *col)
{
    (*row) ++;
}

void adjust_pos_SW(int *row, int *col)
{
    (*row) ++;
    (*col) --;
}

void adjust_pos_W(int *row, int *col)
{
    (*col) --;
}

void adjust_pos_NW(int *row, int *col)
{
    (*row) --;
    (*col) --;
}