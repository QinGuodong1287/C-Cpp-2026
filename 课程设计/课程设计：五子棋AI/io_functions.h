#ifndef _IO_FUNCTIONS_H_
#define _IO_FUNCTIONS_H_

#include <stdio.h>

void uni_printf(const char *format, ...);
void uni_fprintf(FILE *stream, const char *format, ...);
void uni_print_err(const char *format, ...);

#endif