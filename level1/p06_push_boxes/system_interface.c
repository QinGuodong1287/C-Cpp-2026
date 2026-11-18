#include "system_interface.h"

#include <wchar.h>
#include <Windows.h>

void clear_screen()
{
    HANDLE hStdOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if(!GetConsoleMode(hStdOut, &mode))
    {
        return;
    }
    DWORD original_mode = mode;
    mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hStdOut, mode);
    const wchar_t *clear_seq = L"\x1b[2J\x1b[H\x1b[3J";
    DWORD written;
    WriteConsoleW(hStdOut, clear_seq, (DWORD)wcslen(clear_seq), &written, NULL);
    SetConsoleMode(hStdOut, original_mode);
}