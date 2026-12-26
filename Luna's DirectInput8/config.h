#pragma once

#include "directinput.h"

#ifdef DOWS
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#ifndef _ERRNO_T_DEFINED
#define _ERRNO_T_DEFINED
typedef int errno_t;
#endif

static inline errno_t fopen_s(FILE** f, const char* name, const char* mode) {
    *f = fopen(name, mode);
    return *f ? 0 : 1;
}

static inline wchar_t* _wcsdup(const wchar_t* s) {
    size_t n = wcslen(s) + 1;
    wchar_t* d = malloc(n * sizeof(wchar_t));
    if (d)
        memcpy(d, s, n * sizeof(wchar_t));
    return d;
}

static inline errno_t strncpy_s(char* dest, size_t sz, const char* src, size_t count) {
    strncpy(dest, src, sz - 1);
    dest[sz - 1] = '\0';
    return 0;
}

static inline int _itoa_s(int value, char* dest, size_t sz, int radix) {
    return sprintf(dest, "%d", value) < (int)sz ? 0 : 34;
}

static inline errno_t _gcvt_s(char* dest, size_t sz, double value, int precision) {
    if (gcvt(value, precision, dest) == NULL && sz > 0)
        dest[0] = '\0';

    return 0;
}

#define Edit_LimitText(hdlg, nmax) SendMessageW((hdlg), EM_LIMITTEXT, (WPARAM)(nmax), 0)
#endif

typedef struct Modifier {
    BYTE keybind;
    float multiplierX;
    float multiplierY;
} Modifier;

typedef struct Config {
    int configVersion;

    BYTE keybindDpadRight;
    BYTE keybindDpadLeft;
    BYTE keybindDpadDown;
    BYTE keybindDpadUp;
    BYTE keybindStart;
    BYTE keybindZ;
    BYTE keybindB;
    BYTE keybindA;
    BYTE keybindCRight;
    BYTE keybindCLeft;
    BYTE keybindCDown;
    BYTE keybindCUp;
    BYTE keybindR;
    BYTE keybindL;

    BYTE keybindRight;
    BYTE keybindLeft;
    BYTE keybindDown;
    BYTE keybindUp;

    BYTE rangeCardinalX;
    BYTE rangeCardinalY;
    BYTE rangeDiagonalX;
    BYTE rangeDiagonalY;

    Modifier modifiers[50];
} Config;

extern Config config;

static Config defaultConfig = {
    .configVersion = 0x0100,

    .keybindDpadRight = 0x27, //�
    .keybindDpadLeft = 0x26, //L
    .keybindDpadDown = 0x34, //.
    .keybindDpadUp = 0x19, //P
    .keybindStart = 0x1C, //Enter
    .keybindZ = 0x2C, //Z
    .keybindB = 0x2E, //C
    .keybindA = 0x2D, //X
    .keybindCRight = 0x4D, //Numpad6
    .keybindCLeft = 0x4B, //Numpad4
    .keybindCDown = 0x50, //Numpad2
    .keybindCUp = 0x48, //Numpad8
    .keybindR = 0x1F, //S
    .keybindL = 0x1E, //A

    .keybindRight = 0xCD, //Right arrow key
    .keybindLeft = 0xCB, //Left arrow key
    .keybindDown = 0xD0, //Down arrow key
    .keybindUp = 0xC8, //Up arrow key

    .rangeCardinalX = 126,
    .rangeCardinalY = 126, //These need to be limited to 127 max.
    .rangeDiagonalX = 90,
    .rangeDiagonalY = 89,

    .modifiers = {
        {0x2A, 0.2f , 0.2f},
        {0x39, 1.0f , 0.58f},
        {0x2F, 0.58f, 1.f}
    }
};

void saveConfig(void);
void loadConfig(void);
void restoreDefaults(void);
