#ifndef _PRIME_H_
#define _PRIME_H_

#include <stdbool.h>
#include <math.h>

bool is_prime(unsigned int num)
{
    if(num < 2)
    {
        return false;
    }
    unsigned int max_i = (unsigned int)sqrt(num);
    for(unsigned int i = 2; i <= max_i; i ++)
    {
        if(num % i == 0)
        {
            return false;
        }
    }
    return true;
}

#endif