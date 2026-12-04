/* 中文：模拟器替身，只保留类型。/ English: Simulator shim, types only. */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#define CST836U_MAX_POINTS 2
typedef void* cst836u_handle_t;
typedef struct { bool active; uint16_t x, y; } cst836u_point_t;
typedef struct { bool touched; uint8_t count; uint16_t x, y; cst836u_point_t points[2]; uint8_t raw[15]; } cst836u_touch_t;
typedef struct { int unused; } cst836u_info_t;
