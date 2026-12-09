#include "random.h"

#include <stdlib.h>
#include <time.h>

#include "data_structure.h"

void random_init()
{
    srand(time(NULL));
}

Position random_position()
{
    Position pos = {rand() % MAP_ROWS, rand() % MAP_COLS};
    return pos;
}