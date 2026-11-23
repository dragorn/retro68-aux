/* <math.h>: C99 additions (libaux's math.c), built on gcc builtins where
   they are macros */
#ifndef __auxext_math_h
#define __auxext_math_h

#ifdef __cplusplus
extern "C" {
#endif

#ifndef FP_NAN
#define FP_NAN 0
#define FP_INFINITE 1
#define FP_ZERO 2
#define FP_SUBNORMAL 3
#define FP_NORMAL 4
#endif

#define FP_ILOGB0 (-2147483647 - 1)
#define FP_ILOGBNAN 2147483647
#define MATH_ERRNO 1
#define MATH_ERREXCEPT 2
#define math_errhandling MATH_ERRNO

#define fpclassify(x) \
    __builtin_fpclassify(FP_NAN, FP_INFINITE, FP_NORMAL, FP_SUBNORMAL, FP_ZERO, x)
#define isfinite(x) __builtin_isfinite(x)
#define isinf(x) __builtin_isinf_sign(x)
#define isnan(x) __builtin_isnan(x)
#define isnormal(x) __builtin_isnormal(x)
#define signbit(x) __builtin_signbit(x)
#define isgreater(x, y) __builtin_isgreater(x, y)
#define isgreaterequal(x, y) __builtin_isgreaterequal(x, y)
#define isless(x, y) __builtin_isless(x, y)
#define islessequal(x, y) __builtin_islessequal(x, y)
#define islessgreater(x, y) __builtin_islessgreater(x, y)
#define isunordered(x, y) __builtin_isunordered(x, y)

#ifndef HUGE_VALF
#define HUGE_VALF __builtin_huge_valf()
#define HUGE_VALL __builtin_huge_vall()
#define INFINITY __builtin_inff()
#define NAN __builtin_nanf("")
#endif

#ifndef M_E
#define M_E 2.7182818284590452354
#define M_LOG2E 1.4426950408889634074
#define M_LOG10E 0.43429448190325182765
#define M_LN2 0.69314718055994530942
#define M_LN10 2.30258509299404568402
#define M_PI 3.14159265358979323846
#define M_PI_2 1.57079632679489661923
#define M_PI_4 0.78539816339744830962
#define M_1_PI 0.31830988618379067154
#define M_2_PI 0.63661977236758134308
#define M_2_SQRTPI 1.12837916709551257390
#define M_SQRT2 1.41421356237309504880
#define M_SQRT1_2 0.70710678118654752440
#endif

/* the 68881 evaluates everything in extended precision */
typedef long double float_t;
typedef long double double_t;

/* in libm, but A/UX only declares them without _POSIX_SOURCE */
double erf(double __x);
double erfc(double __x);
double gamma(double __x);
double hypot(double __x, double __y);
extern int signgam;

#define __AUX_MATH1(n) float n##f(float __x); long double n##l(long double __x);
#define __AUX_MATH2(n) \
    float n##f(float __x, float __y); long double n##l(long double __x, long double __y);
#define __AUX_MATHD1(n) double n(double __x); __AUX_MATH1(n)
#define __AUX_MATHD2(n) double n(double __x, double __y); __AUX_MATH2(n)

/* C89 functions: A/UX declares the double versions */
__AUX_MATH1(acos) __AUX_MATH1(asin) __AUX_MATH1(atan) __AUX_MATH2(atan2)
__AUX_MATH1(cos) __AUX_MATH1(sin) __AUX_MATH1(tan)
__AUX_MATH1(cosh) __AUX_MATH1(sinh) __AUX_MATH1(tanh)
__AUX_MATH1(exp) __AUX_MATH1(log) __AUX_MATH1(log10) __AUX_MATH2(pow)
__AUX_MATH1(sqrt) __AUX_MATH1(ceil) __AUX_MATH1(fabs) __AUX_MATH1(floor) __AUX_MATH2(fmod)
__AUX_MATH1(erf) __AUX_MATH1(erfc) __AUX_MATH2(hypot)
float frexpf(float __x, int *__e);
long double frexpl(long double __x, int *__e);
float ldexpf(float __x, int __e);
long double ldexpl(long double __x, int __e);
float modff(float __x, float *__ip);
long double modfl(long double __x, long double *__ip);

/* C99 functions */
__AUX_MATHD1(acosh) __AUX_MATHD1(asinh) __AUX_MATHD1(atanh)
__AUX_MATHD1(exp2) __AUX_MATHD1(expm1) __AUX_MATHD1(log1p) __AUX_MATHD1(log2)
__AUX_MATHD1(logb) __AUX_MATHD1(cbrt) __AUX_MATHD1(lgamma) __AUX_MATHD1(tgamma)
__AUX_MATHD1(nearbyint) __AUX_MATHD1(rint) __AUX_MATHD1(round) __AUX_MATHD1(trunc)
__AUX_MATHD2(remainder) __AUX_MATHD2(copysign) __AUX_MATHD2(nextafter)
__AUX_MATHD2(fdim) __AUX_MATHD2(fmax) __AUX_MATHD2(fmin)

int ilogb(double __x);
int ilogbf(float __x);
int ilogbl(long double __x);
double scalbn(double __x, int __n);
float scalbnf(float __x, int __n);
long double scalbnl(long double __x, int __n);
double scalbln(double __x, long __n);
float scalblnf(float __x, long __n);
long double scalblnl(long double __x, long __n);
long lrint(double __x);
long lrintf(float __x);
long lrintl(long double __x);
long long llrint(double __x);
long long llrintf(float __x);
long long llrintl(long double __x);
long lround(double __x);
long lroundf(float __x);
long lroundl(long double __x);
long long llround(double __x);
long long llroundf(float __x);
long long llroundl(long double __x);
double remquo(double __x, double __y, int *__q);
float remquof(float __x, float __y, int *__q);
long double remquol(long double __x, long double __y, int *__q);
double nan(const char *__s);
float nanf(const char *__s);
long double nanl(const char *__s);
double nexttoward(double __x, long double __y);
float nexttowardf(float __x, long double __y);
long double nexttowardl(long double __x, long double __y);
double fma(double __x, double __y, double __z);
float fmaf(float __x, float __y, float __z);
long double fmal(long double __x, long double __y, long double __z);

#undef __AUX_MATH1
#undef __AUX_MATH2
#undef __AUX_MATHD1
#undef __AUX_MATHD2

#ifdef __cplusplus
}
#endif

#endif
