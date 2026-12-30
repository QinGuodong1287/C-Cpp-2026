#include "io_functions.h"

#include <stdio.h>
#include <stdarg.h>
#ifdef _WIN32
#include <string.h>
#include <stdlib.h>
#include <Windows.h>
#endif

static ComMode com_mode = CONSOLE;
#ifdef _WIN32
static HANDLE input_pipe = (HANDLE)0;
static HANDLE output_pipe = (HANDLE)0;
static HANDLE error_pipe = (HANDLE)0;
#else
static int input_pipe = 0;
static int output_pipe = 0;
static int error_pipe = 0;
#endif

void connect_pipe(const char *input_pipe_name, const char *output_pipe_name, const char *error_pipe_name)
{
    // If *_pipe_name is NULL, skip it.
#ifdef _WIN32
    int wcstr_len = 0;
    if(input_pipe_name != NULL)
    {
        wcstr_len = MultiByteToWideChar(CP_UTF8, 0, input_pipe_name, strlen(input_pipe_name), NULL, 0);
        LPCWSTR input_pipe_name_wcstr = (LPCWSTR)malloc((wcstr_len + 1) * sizeof(WCHAR));
        memset(input_pipe_name_wcstr, 0, (wcstr_len + 1) * sizeof(WCHAR));
        MultiByteToWideChar(CP_UTF8, 0, input_pipe_name, strlen(input_pipe_name), input_pipe_name_wcstr, wcstr_len);
        input_pipe = CreateFileW(input_pipe_name_wcstr, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
        if(input_pipe == INVALID_HANDLE_VALUE)
        {
            input_pipe = (HANDLE)0;
        }
        free(input_pipe_name_wcstr);
        input_pipe_name_wcstr = NULL;
    }
    if(output_pipe_name != NULL)
    {
        wcstr_len = MultiByteToWideChar(CP_UTF8, 0, output_pipe_name, strlen(output_pipe_name), NULL, 0);
        LPCWSTR output_pipe_name_wcstr = (LPCWSTR)malloc((wcstr_len + 1) * sizeof(WCHAR));
        memset(output_pipe_name_wcstr, 0, (wcstr_len + 1) * sizeof(WCHAR));
        MultiByteToWideChar(CP_UTF8, 0, output_pipe_name, strlen(output_pipe_name), output_pipe_name_wcstr, wcstr_len);
        output_pipe = CreateFileW(output_pipe_name_wcstr, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if(output_pipe == INVALID_HANDLE_VALUE)
        {
            output_pipe = (HANDLE)0;
        }
        free(output_pipe_name_wcstr);
        output_pipe_name_wcstr = NULL;
    }
    if(error_pipe_name != NULL)
    {
        wcstr_len = MultiByteToWideChar(CP_UTF8, 0, error_pipe_name, strlen(error_pipe_name), NULL, 0);
        LPCWSTR error_pipe_name_wcstr = (LPCWSTR)malloc((wcstr_len + 1) * sizeof(WCHAR));
        memset(error_pipe_name_wcstr, 0, (wcstr_len + 1) * sizeof(WCHAR));
        MultiByteToWideChar(CP_UTF8, 0, error_pipe_name, strlen(error_pipe_name), error_pipe_name_wcstr, wcstr_len);
        error_pipe = CreateFileW(error_pipe_name_wcstr, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if(error_pipe == INVALID_HANDLE_VALUE)
        {
            error_pipe = (HANDLE)0;
        }
        free(error_pipe_name_wcstr);
        error_pipe_name_wcstr = NULL;
    }
    if(input_pipe != (HANDLE)0 || output_pipe != (HANDLE)0 || error_pipe != (HANDLE)0)
    {
        com_mode = WIN32_PIPE;
    }
#endif
}

void close_pipe()
{
#ifdef _WIN32
    if(input_pipe != (HANDLE)0)
    {
        CloseHandle(input_pipe);
        input_pipe = (HANDLE)0;
    }
    if(output_pipe != (HANDLE)0)
    {
        CloseHandle(output_pipe);
        output_pipe = (HANDLE)0;
    }
    if(error_pipe != (HANDLE)0)
    {
        CloseHandle(error_pipe);
        error_pipe = (HANDLE)0;
    }
#endif
    com_mode = CONSOLE;
}

int uni_printf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
#ifdef _WIN32
    if(output_pipe != (HANDLE)0)
    {
        va_list args_copy;
        va_copy(args_copy, args);
        char buffer[1];
        int expected_size = vsnprintf(buffer, 1, format, args_copy);
        va_end(args_copy);
        char *expected_buffer = (char *)malloc((expected_size + 1) * sizeof(char));
        expected_buffer[expected_size] = '\0';
        vsnprintf(expected_buffer, expected_size + 1, format, args);
        DWORD bytes_written;
        WriteFile(output_pipe, expected_buffer, expected_size, &bytes_written, NULL);
        free(expected_buffer);
        expected_buffer = NULL;
        va_end(args);
        return expected_size;
    }
#endif
    int retcode = vprintf(format, args);
#ifndef DISBLE_OUTPUT_FLUSH
    fflush(stdout);
#endif
    va_end(args);
    return retcode;
}

int uni_fprintf(FILE *stream, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int retcode = vfprintf(stream, format, args);
#ifndef DISABLE_OUTPUT_FLUSH
    fflush(stream);
#endif
    va_end(args);
    return retcode;
}

int uni_print_err(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int retcode = uni_print_err_va(format, args);
    va_end(args);
    return retcode;
}

int uni_print_err_va(const char *format, va_list args)
{
#ifdef _WIN32
    if(error_pipe != (HANDLE)0)
    {
        va_list args_copy;
        va_copy(args_copy, args);
        char buffer[1];
        int expected_size = vsnprintf(buffer, 1, format, args_copy);
        va_end(args_copy);
        char *expected_buffer = (char *)malloc((expected_size + 1) * sizeof(char));
        expected_buffer[expected_size] = '\0';
        vsnprintf(expected_buffer, expected_size + 1, format, args);
        DWORD bytes_written;
        WriteFile(error_pipe, expected_buffer, expected_size, &bytes_written, NULL);
        free(expected_buffer);
        expected_buffer = NULL;
        va_end(args);
        return expected_size;
    }
#endif
    int retcode = vfprintf(stderr, format, args);
#ifndef DISABLE_OUTPUT_FLUSH
    fflush(stderr);
#endif
    return retcode;
}

int uni_scanf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int retcode = 0;
#ifdef _WIN32
    char line[1024];
    uni_readline(line, 1024);
    retcode = vsscanf(line, format, args);
    va_end(args);
    return retcode;
#endif
    retcode = vscanf(format, args);
    va_end(args);
    return retcode;
}

void uni_readline(char *buffer, size_t size)
{
    char c;
    for(size_t i = 0; i < size; i ++)
    {
#ifdef _WIN32
        if(input_pipe != (HANDLE)0)
        {
            DWORD bytes_read;
            ReadFile(input_pipe, &c, 1, &bytes_read, NULL);
        }
        else
        {
            c = getchar();
        }
#else
        c = getchar();
#endif
        if(c == EOF)
        {
            break;
        }
        *(buffer ++) = c;
        if(c == '\n')
        {
            break;
        }
    }
    *buffer = '\0';
}

int uni_log_err(const char *identifier, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    size_t identifier_length;
    size_t final_format_length;
    char *final_format;
    if(identifier != NULL)
    {
        identifier_length = strlen(identifier);
        final_format_length = identifier_length + 2 + strlen(format);
        final_format = (char *)malloc((final_format_length + 1) * sizeof(char));
        strcpy(final_format, identifier);
        strcpy(final_format + identifier_length, ": ");
        strcpy(final_format + identifier_length + 2, format);
    }
    else
    {
        identifier_length = 0;
        final_format_length = strlen(format);
        final_format = (char *)malloc((final_format_length + 1) * sizeof(char));
        strcpy(final_format, format);
    }
    final_format[final_format_length] = '\0';
    int retcode = uni_print_err_va(final_format, args);
    free(final_format);
    final_format = NULL;
    va_end(args);
    return 0;
}
