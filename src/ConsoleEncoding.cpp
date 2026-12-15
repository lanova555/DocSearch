#include "ConsoleEncoding.h"
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>

#else

#include <clocale>
#endif

void configureConsoleEncoding() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#else

    std::setlocale(LC_CTYPE, "");
#endif
}