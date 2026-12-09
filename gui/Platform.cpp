#include "Platform.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <iostream>
#endif

bool findEmbeddedResource(const char* name, const void*& data, std::size_t& size) {
#ifdef _WIN32
    HRSRC resource = FindResourceA(nullptr, name, MAKEINTRESOURCEA(10));  // 10 = RT_RCDATA (raw bytes)
    if (resource == nullptr) {
        return false;
    }
    HGLOBAL handle = LoadResource(nullptr, resource);
    if (handle == nullptr) {
        return false;
    }
    data = LockResource(handle);  // the bytes are part of the exe itself, so they never go away
    size = SizeofResource(nullptr, resource);
    return data != nullptr && size > 0;
#else
    (void)name;
    (void)data;
    (void)size;
    return false;
#endif
}

void showErrorBox(const std::string& message) {
#ifdef _WIN32
    MessageBoxA(nullptr, message.c_str(), "Royal Chess", MB_OK | MB_ICONERROR);
#else
    std::cerr << "Royal Chess: " << message << std::endl;
#endif
}
