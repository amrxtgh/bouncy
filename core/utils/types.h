#pragma once

// Library headers come before the macros below, so the macros cannot rewrite them.
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef uint8_t u8;
typedef uint32_t u32;
typedef int32_t s32;
typedef int32_t b32;
typedef float f32;
typedef double f64;

#define internal static
#define global_variable static
#define local_persist static

#define ArrayCount(Array) (sizeof(Array) / sizeof((Array)[0]))
#define Assert(Expression) assert(Expression)

#define EPSILON 1e-5
#define PI 3.14159265358979323846

inline f64 Minimum(f64 A, f64 B) {return (A < B) ? A : B;}
inline f64 Maximum(f64 A, f64 B) {return (A > B) ? A : B;}
inline f64 Clamp(f64 Min, f64 Value, f64 Max) {return Minimum(Maximum(Value, Min), Max);}
inline f64 Radians(f64 Degrees) {return Degrees * PI / 180.0;}
inline b32 NearlyEqual(f64 A, f64 B) {return fabs(A - B) <= EPSILON;}
