#ifndef _IO_FUNCTIONS_H_
#define _IO_FUNCTIONS_H_

#include <stdio.h>
#include <stdarg.h>

typedef enum ComMode
{
    CONSOLE,
    WIN32_PIPE,
    LINUX_PIPE,
    MACOS_PIPE
} ComMode;

void connect_pipe(const char *input_pipe_name, const char *output_pipe_name, const char *error_pipe_name);
void close_pipe();

int uni_printf(const char *format, ...);
int uni_fprintf(FILE *stream, const char *format, ...);
int uni_print_err(const char *format, ...);
int uni_print_err_va(const char *format, va_list args);
int uni_scanf(const char *format, ...);
void uni_readline(char *buffer, size_t size);
int uni_log_err(const char *identifier, const char *format, ...);

#endif