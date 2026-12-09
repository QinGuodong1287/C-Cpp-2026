#ifndef _BASE_FUNCTIONS_H_
#define _BASE_FUNCTIONS_H_

// Position adjustment functions.
typedef void (*adjust_pos_func)(int *, int *);

void adjust_pos_N(int *row, int *col);
void adjust_pos_NE(int *row, int *col);
void adjust_pos_E(int *row, int *col);
void adjust_pos_SE(int *row, int *col);
void adjust_pos_S(int *row, int *col);
void adjust_pos_SW(int *row, int *col);
void adjust_pos_W(int *row, int *col);
void adjust_pos_NW(int *row, int *col);

extern adjust_pos_func adjustors[8];

#endif