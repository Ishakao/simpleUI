#pragma once

void SetConsoleUTF8();

#ifdef _WIN32
    const wchar_t* GetFile();
#elif defined(__linux__)
    const char* GetFile();
#endif