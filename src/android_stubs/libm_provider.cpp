// Phase 1.5 - libm.so provider (bionic version tag LIBC).
//
// Forwards the libm surface libroblox.so requires to the Linux glibc runtime
// via dlsym-resolved real implementations (dlsym is not shadowed here).
//
// UNVERIFIED: provider implementation is a Phase 1 stand-in; live validation
//   against the real libroblox.so is pending.

#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <dlfcn.h>

extern "C" {

double sin(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "sin");
    return g(x);
}

double cos(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "cos");
    return g(x);
}

double tan(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "tan");
    return g(x);
}

double asin(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "asin");
    return g(x);
}

double acos(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "acos");
    return g(x);
}

double atan(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "atan");
    return g(x);
}

double atan2(double y, double x) {
    static double (*g)(double, double) = (double (*)(double, double))dlsym(RTLD_NEXT, "atan2");
    return g(y, x);
}

double sinh(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "sinh");
    return g(x);
}

double cosh(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "cosh");
    return g(x);
}

double tanh(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "tanh");
    return g(x);
}

double exp(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "exp");
    return g(x);
}

double exp2(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "exp2");
    return g(x);
}

double log(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "log");
    return g(x);
}

double log2(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "log2");
    return g(x);
}

double log10(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "log10");
    return g(x);
}

double log1p(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "log1p");
    return g(x);
}

double pow(double a, double b) {
    static double (*g)(double, double) = (double (*)(double, double))dlsym(RTLD_NEXT, "pow");
    return g(a, b);
}

double sqrt(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "sqrt");
    return g(x);
}

double cbrt(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "cbrt");
    return g(x);
}

double hypot(double x, double y) {
    static double (*g)(double, double) = (double (*)(double, double))dlsym(RTLD_NEXT, "hypot");
    return g(x, y);
}

double floor(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "floor");
    return g(x);
}

double ceil(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "ceil");
    return g(x);
}

double round(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "round");
    return g(x);
}

double trunc(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_NEXT, "trunc");
    return g(x);
}

long lround(double x) {
    static long (*g)(double) = (long (*)(double))dlsym(RTLD_NEXT, "lround");
    return g(x);
}

long long llround(double x) {
    static long long (*g)(double) = (long long (*)(double))dlsym(RTLD_NEXT, "llround");
    return g(x);
}

double modf(double x, double* i) {
    static double (*g)(double, double*) = (double (*)(double, double*))dlsym(RTLD_NEXT, "modf");
    return g(x, i);
}

double frexp(double x, int* e) {
    static double (*g)(double, int*) = (double (*)(double, int*))dlsym(RTLD_NEXT, "frexp");
    return g(x, e);
}

double ldexp(double x, int e) {
    static double (*g)(double, int) = (double (*)(double, int))dlsym(RTLD_NEXT, "ldexp");
    return g(x, e);
}

double fmod(double x, double y) {
    static double (*g)(double, double) = (double (*)(double, double))dlsym(RTLD_NEXT, "fmod");
    return g(x, y);
}

double nan(const char* tag) {
    static double (*g)(const char*) = (double (*)(const char*))dlsym(RTLD_NEXT, "nan");
    return g(tag);
}

float sinf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "sinf");
    return g(x);
}

float cosf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "cosf");
    return g(x);
}

float tanf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "tanf");
    return g(x);
}

float asinf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "asinf");
    return g(x);
}

float acosf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "acosf");
    return g(x);
}

float atanf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "atanf");
    return g(x);
}

float atan2f(float y, float x) {
    static float (*g)(float, float) = (float (*)(float, float))dlsym(RTLD_NEXT, "atan2f");
    return g(y, x);
}

float sinhf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "sinhf");
    return g(x);
}

float coshf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "coshf");
    return g(x);
}

float tanhf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "tanhf");
    return g(x);
}

float expf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "expf");
    return g(x);
}

float exp2f(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "exp2f");
    return g(x);
}

float logf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "logf");
    return g(x);
}

float log2f(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "log2f");
    return g(x);
}

float log10f(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "log10f");
    return g(x);
}

float log1pf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "log1pf");
    return g(x);
}

double nextafter(double x, double y) {
    static double (*g)(double, double) = (double (*)(double, double))dlsym(RTLD_NEXT, "nextafter");
    return g(x, y);
}

double nexttoward(double x, long double y) {
    static double (*g)(double, long double) = (double (*)(double, long double))dlsym(RTLD_NEXT, "nexttoward");
    return g(x, y);
}

float nextafterf(float x, float y) {
    static float (*g)(float, float) = (float (*)(float, float))dlsym(RTLD_NEXT, "nextafterf");
    return g(x, y);
}

float nexttowardf(float x, long double y) {
    static float (*g)(float, long double) = (float (*)(float, long double))dlsym(RTLD_NEXT, "nexttowardf");
    return g(x, y);
}

float powf(float a, float b) {
    static float (*g)(float, float) = (float (*)(float, float))dlsym(RTLD_NEXT, "powf");
    return g(a, b);
}

float sqrtf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "sqrtf");
    return g(x);
}

float cbrtf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "cbrtf");
    return g(x);
}

float hypotf(float x, float y) {
    static float (*g)(float, float) = (float (*)(float, float))dlsym(RTLD_NEXT, "hypotf");
    return g(x, y);
}

float floorf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "floorf");
    return g(x);
}

float ceilf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "ceilf");
    return g(x);
}

float roundf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "roundf");
    return g(x);
}

float truncf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_NEXT, "truncf");
    return g(x);
}

long lroundf(float x) {
    static long (*g)(float) = (long (*)(float))dlsym(RTLD_NEXT, "lroundf");
    return g(x);
}

long long llroundf(float x) {
    static long long (*g)(float) = (long long (*)(float))dlsym(RTLD_NEXT, "llroundf");
    return g(x);
}

float modff(float x, float* i) {
    static float (*g)(float, float*) = (float (*)(float, float*))dlsym(RTLD_NEXT, "modff");
    return g(x, i);
}

float frexpf(float x, int* e) {
    static float (*g)(float, int*) = (float (*)(float, int*))dlsym(RTLD_NEXT, "frexpf");
    return g(x, e);
}

float ldexpf(float x, int e) {
    static float (*g)(float, int) = (float (*)(float, int))dlsym(RTLD_NEXT, "ldexpf");
    return g(x, e);
}

float fmodf(float x, float y) {
    static float (*g)(float, float) = (float (*)(float, float))dlsym(RTLD_NEXT, "fmodf");
    return g(x, y);
}


}  // extern "C"
