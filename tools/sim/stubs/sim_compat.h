/* 中文：模拟器强制包含：补齐 newlib 有而 mingw 没有的函数。/ English: Force-included; adds newlib functions missing on mingw. */
#pragma once
#include <string.h>
#include <stddef.h>
static inline size_t sim_strlcpy(char* d, const char* s, size_t n) {
    size_t l = strlen(s);
    if (n) { size_t c = l < n - 1 ? l : n - 1; memcpy(d, s, c); d[c] = 0; }
    return l;
}
#define strlcpy sim_strlcpy
/* Windows 的 open() 默认文本模式，会弄坏字体文件读取。/ Windows open() defaults to text mode and corrupts font reads. */
#ifdef _WIN32
#include <fcntl.h>
#undef O_RDONLY
#define O_RDONLY (_O_RDONLY | _O_BINARY)
#endif
