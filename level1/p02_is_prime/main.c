#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <math.h>
#include <stdbool.h>

#include "prime.h"

int main()
{
    unsigned int num;
    scanf("%u", &num);
    if(is_prime(num))
    {
        printf("%u is a prime number.\n", num);
    }
    else
    {
        printf("%u is not a prime number.\n", num);
    }
    return 0;
}