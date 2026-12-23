#include "io_functions.h"

#include <stdio.h>
#include <stdarg.h>

void uni_printf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vprintf(format, args);
#ifndef DISBLE_OUTPUT_FLUSH
    fflush(stdout);
#endif
    va_end(args);
}

void uni_fprintf(FILE *stream, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vfprintf(stream, format, args);
#ifndef DISABLE_OUTPUT_FLUSH
    fflush(stream);
#endif
    va_end(args);
}

void uni_print_err(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
#ifndef DISABLE_OUTPUT_FLUSH
    fflush(stderr);
#endif
    va_end(args);
}
