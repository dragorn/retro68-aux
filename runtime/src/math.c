/* C99 <math.h> functions missing from A/UX 3.1's libm.
   Rounding, scaling and remainder functions are exact and done in long
   double; the double and float versions use them.  The long double
   versions of the transcendental functions only have double precision. */
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>

extern int signgam;

typedef union
{
    long double x;
    struct
    {
        unsigned short se, pad;
        unsigned long hi, lo;
    } w;
} xbits;

#define TWO63 9223372036854775808.0L

static long double domain_error(void)
{
    errno = EDOM;
    return __builtin_nanl("");
}

static long double pole_error(int neg)
{
    errno = ERANGE;
    return neg ? -__builtin_huge_vall() : __builtin_huge_vall();
}

/* rounding: adding 2^63 leaves no fraction bits in the 64-bit mantissa */

long double copysignl(long double x, long double y)
{
    xbits a, b;
    a.x = x;
    b.x = y;
    a.w.se = (a.w.se & 0x7fff) | (b.w.se & 0x8000);
    return a.x;
}

long double fabsl(long double x)
{
    return copysignl(x, 1.0L);
}

static long double signed_zero(long double r, long double x)
{
    return r == 0 ? copysignl(0.0L, x) : r;
}

long double rintl(long double x)
{
    long double a = fabsl(x);
    if (!(a < TWO63))
        return x;
    a = (a + TWO63) - TWO63;
    return copysignl(a, x);
}

long double nearbyintl(long double x)
{
    return rintl(x);
}

long double truncl(long double x)
{
    long double r = rintl(x);
    if (fabsl(r) > fabsl(x))
        r -= copysignl(1.0L, x);
    return signed_zero(r, x);
}

long double floorl(long double x)
{
    long double r = rintl(x);
    if (r > x)
        r -= 1.0L;
    return signed_zero(r, x);
}

long double ceill(long double x)
{
    long double r = rintl(x);
    if (r < x)
        r += 1.0L;
    return signed_zero(r, x);
}

long double roundl(long double x)
{
    long double t = truncl(x);
    if (fabsl(x - t) >= 0.5L)
        t += copysignl(1.0L, x);
    return t;
}

long lrintl(long double x) { return (long)rintl(x); }
long long llrintl(long double x) { return (long long)rintl(x); }
long lroundl(long double x) { return (long)roundl(x); }
long long llroundl(long double x) { return (long long)roundl(x); }

long double modfl(long double x, long double *ip)
{
    *ip = truncl(x);
    if (__builtin_isinf(x))
        return copysignl(0.0L, x);
    return copysignl(x - *ip, x);
}

/* exponent */

long double frexpl(long double x, int *e)
{
    xbits b;
    int ex;

    b.x = x;
    ex = b.w.se & 0x7fff;
    if (x == 0 || ex == 0x7fff)
    {
        *e = 0;
        return x;
    }
    if (ex == 0)
    {
        x = frexpl(x * 0x1p64L, e);
        *e -= 64;
        return x;
    }
    *e = ex - 16382;
    b.w.se = (b.w.se & 0x8000) | 16382;
    return b.x;
}

/* 2^k for -16382 <= k <= 16383 */
static long double pow2l(int k)
{
    xbits b;
    b.w.se = (unsigned short)(k + 16383);
    b.w.pad = 0;
    b.w.hi = 0x80000000;
    b.w.lo = 0;
    return b.x;
}

long double ldexpl(long double x, int n)
{
    while (n > 16383 && !__builtin_isinf(x) && x != 0)
    {
        x *= pow2l(16383);
        n -= 16383;
    }
    while (n < -16382 && !__builtin_isinf(x) && x != 0)
    {
        x *= pow2l(-16382);
        n += 16382;
    }
    if (n > 16383 || n < -16382)
        return x;
    return x * pow2l(n);
}

long double scalbnl(long double x, int n) { return ldexpl(x, n); }

long double scalblnl(long double x, long n)
{
    return ldexpl(x, n > INT_MAX ? INT_MAX : n < INT_MIN ? INT_MIN : (int)n);
}

int ilogbl(long double x)
{
    int e;
    if (x == 0)
        return FP_ILOGB0;
    if (__builtin_isnan(x))
        return FP_ILOGBNAN;
    if (__builtin_isinf(x))
        return INT_MAX;
    frexpl(x, &e);
    return e - 1;
}

long double logbl(long double x)
{
    int e;
    if (x == 0)
        return pole_error(1);
    if (__builtin_isnan(x))
        return x;
    if (__builtin_isinf(x))
        return fabsl(x);
    frexpl(x, &e);
    return e - 1;
}

/* remainders, by exact shift and subtract */

long double fmodl(long double x, long double y)
{
    long double ax = fabsl(x), t;
    int ex, ey, k;

    if (__builtin_isnan(x) || __builtin_isnan(y))
        return x + y;
    if (__builtin_isinf(x) || y == 0)
        return domain_error();
    if (ax < fabsl(y))
        return x;
    frexpl(ax, &ex);
    frexpl(y, &ey);
    t = ldexpl(fabsl(y), ex - ey);
    for (k = ex - ey; k >= 0; k--)
    {
        if (ax >= t)
            ax -= t;
        t *= 0.5L;
    }
    return copysignl(ax, x);
}

long double remquol(long double x, long double y, int *quo)
{
    long double ax = fabsl(x), ay = fabsl(y), r;
    unsigned q = 0;
    int k;

    *quo = 0;
    if (__builtin_isnan(x) || __builtin_isnan(y))
        return x + y;
    if (__builtin_isinf(x) || y == 0)
        return domain_error();
    /* the low three bits of the quotient */
    if (ay <= LDBL_MAX / 8)
        ax = fabsl(fmodl(ax, ay * 8));
    for (k = 2; k >= 0; k--)
    {
        long double t = ay * (1 << k);
        if (!__builtin_isinf(t) && ax >= t)
        {
            ax -= t;
            q += 1u << k;
        }
    }
    if (ax > ay * 0.5L || (ax == ay * 0.5L && (q & 1)))
    {
        ax -= ay;
        q++;
    }
    r = signbit(x) ? -ax : ax;
    q &= 7;
    *quo = signbit(x) != signbit(y) ? -(int)q : (int)q;
    return signed_zero(r, x);
}

long double remainderl(long double x, long double y)
{
    int q;
    return remquol(x, y, &q);
}

/* neighbours: one unit in the last place of a type with BITS mantissa bits */

static long double next(long double x, long double y, int bits, long double tiny)
{
    long double m, ulp;
    int e;

    if (__builtin_isnan(x) || __builtin_isnan(y))
        return x + y;
    if (x == y)
        return y;
    if (x == 0)
        return y > 0 ? tiny : -tiny;
    m = frexpl(x, &e);
    if (__builtin_isinf(x))
        ulp = 0;
    else if ((fabsl(m) == 0.5L) && ((x > 0) == (y < x)))
        ulp = ldexpl(1.0L, e - bits - 1);
    else
        ulp = ldexpl(1.0L, e - bits);
    if (ulp < tiny)
        ulp = tiny;
    if (__builtin_isinf(x))
        return copysignl(LDBL_MAX, x);
    return y > x ? x + ulp : x - ulp;
}

long double nextafterl(long double x, long double y)
{
    return next(x, y, 64, __LDBL_DENORM_MIN__);
}

long double nexttowardl(long double x, long double y)
{
    return nextafterl(x, y);
}

double nextafter(double x, double y)
{
    return (double)next(x, y, 53, __DBL_DENORM_MIN__);
}

double nexttoward(double x, long double y)
{
    return (double)next(x, y, 53, __DBL_DENORM_MIN__);
}

float nextafterf(float x, float y)
{
    return (float)next(x, y, 24, __FLT_DENORM_MIN__);
}

float nexttowardf(float x, long double y)
{
    return (float)next(x, y, 24, __FLT_DENORM_MIN__);
}

/* the rest of the C99 basics */

long double fdiml(long double x, long double y)
{
    if (__builtin_isnan(x) || __builtin_isnan(y))
        return x + y;
    return x > y ? x - y : 0.0L;
}

long double fmaxl(long double x, long double y)
{
    if (__builtin_isnan(x))
        return y;
    if (__builtin_isnan(y))
        return x;
    return x > y || (x == y && !signbit(x)) ? x : y;
}

long double fminl(long double x, long double y)
{
    if (__builtin_isnan(x))
        return y;
    if (__builtin_isnan(y))
        return x;
    return x < y || (x == y && signbit(x)) ? x : y;
}

/* not fused: the product is rounded to long double first */
long double fmal(long double x, long double y, long double z)
{
    return x * y + z;
}

long double nanl(const char *s)
{
    (void)s;
    return __builtin_nanl("");
}

long double sqrtl(long double x)
{
    long double r;
    if (x < 0)
        return domain_error();
    __asm__("fsqrt%.x %1,%0" : "=f"(r) : "f"(x));
    return r;
}

/* double versions of the exact functions above */

double rint(double x) { return (double)rintl(x); }
double nearbyint(double x) { return (double)rintl(x); }
double trunc(double x) { return (double)truncl(x); }
double round(double x) { return (double)roundl(x); }
long lrint(double x) { return lrintl(x); }
long long llrint(double x) { return llrintl(x); }
long lround(double x) { return lroundl(x); }
long long llround(double x) { return llroundl(x); }
double scalbn(double x, int n) { return (double)ldexpl(x, n); }
double scalbln(double x, long n) { return (double)scalblnl(x, n); }
int ilogb(double x) { return ilogbl(x); }
double logb(double x) { return (double)logbl(x); }
double copysign(double x, double y) { return (double)copysignl(x, y); }
double remquo(double x, double y, int *q) { return (double)remquol(x, y, q); }
double remainder(double x, double y) { return (double)remainderl(x, y); }
double fdim(double x, double y) { return (double)fdiml(x, y); }
double fmax(double x, double y) { return (double)fmaxl(x, y); }
double fmin(double x, double y) { return (double)fminl(x, y); }
double fma(double x, double y, double z) { return (double)fmal(x, y, z); }
double nan(const char *s) { (void)s; return __builtin_nan(""); }

/* new double functions, built on libm */

double log1p(double x)
{
    volatile double u = 1.0 + x;

    if (__builtin_isnan(x) || x == __builtin_inf())
        return x;
    if (x < -1)
        return (double)domain_error();
    if (x == -1)
        return (double)pole_error(1);
    if (u == 1.0)
        return x;
    return log(u) * x / (u - 1.0);
}

double expm1(double x)
{
    volatile double u, um1;

    if (__builtin_isnan(x))
        return x;
    if (x > 709.78)
        return (double)pole_error(0);
    if (x < -40)
        return -1.0;
    u = exp(x);
    if (u == 1.0)
        return x;
    um1 = u - 1.0;
    if (um1 == -1.0)
        return -1.0;
    return um1 * x / log(u);
}

double log2(double x)
{
    double m;
    int e;

    if (__builtin_isnan(x) || x == __builtin_inf())
        return x;
    if (x < 0)
        return (double)domain_error();
    if (x == 0)
        return (double)pole_error(1);
    m = frexp(x, &e);
    if (m == 0.5)
        return e - 1;
    if (m < M_SQRT1_2)
    {
        m *= 2;
        e--;
    }
    return e + log(m) * M_LOG2E;
}

double exp2(double x)
{
    if (__builtin_isnan(x))
        return x;
    if (x > 1024)
        return (double)pole_error(0);
    if (x < -1080)
        return 0;
    /* pow only sees the fraction; the scaling is exact */
    {
        double n = floor(x);
        return ldexp(pow(2.0, x - n), (int)n);
    }
}

double cbrt(double x)
{
    double a = fabs(x), r;

    if (x == 0 || __builtin_isnan(x) || __builtin_isinf(x))
        return x;
    r = pow(a, 1.0 / 3.0);
    r -= (r * r * r - a) / (3 * r * r);
    r -= (r * r * r - a) / (3 * r * r);
    return copysign(r, x);
}

double acosh(double x)
{
    double t;

    if (__builtin_isnan(x))
        return x;
    if (x < 1)
        return (double)domain_error();
    if (x > 268435456.0)
        return log(x) + M_LN2;
    t = x - 1;
    return log1p(t + sqrt(2 * t + t * t));
}

double asinh(double x)
{
    double a = fabs(x), t, r;

    if (__builtin_isnan(x) || __builtin_isinf(x) || x == 0)
        return x;
    if (a > 268435456.0)
        r = log(a) + M_LN2;
    else if (a > 2)
        r = log(2 * a + 1 / (sqrt(a * a + 1) + a));
    else
    {
        t = a * a;
        r = log1p(a + t / (1 + sqrt(1 + t)));
    }
    return copysign(r, x);
}

double atanh(double x)
{
    double a = fabs(x);

    if (__builtin_isnan(x))
        return x;
    if (a > 1)
        return (double)domain_error();
    if (a == 1)
        return (double)pole_error(x < 0);
    return copysign(0.5 * log1p(2 * a / (1 - a)), x);
}

/* A/UX's gamma() is ln|gamma(x)| and sets signgam */
double lgamma(double x)
{
    if (__builtin_isnan(x) || __builtin_isinf(x))
        return __builtin_isinf(x) ? __builtin_inf() : x;
    if (x <= 0 && x == trunc(x))
        return (double)pole_error(0);
    if (fabs(x) < 0x1p-60)
        return -log(fabs(x));
    return gamma(x);
}

double tgamma(double x)
{
    double r;

    if (__builtin_isnan(x) || x == __builtin_inf())
        return x;
    if (x == 0)
        return (double)pole_error(signbit(x));
    if (x < 0 && (x == trunc(x) || __builtin_isinf(x)))
        return (double)domain_error();
    if (x > 171.7)
        return (double)pole_error(0);
    if (fabs(x) < 0x1p-60)
        return 1 / x;
    if (x == trunc(x) && x <= 23)
    {
        for (r = 1; x > 1; x--)
            r *= x - 1;
        return r;
    }
    r = exp(gamma(x));
    return signgam < 0 ? -r : r;
}

/* float and long double versions through double */

#define VIA_DOUBLE1(n) \
    float n##f(float x) { return (float)n(x); } \
    long double n##l(long double x) { return n((double)x); }
#define VIA_DOUBLE2(n) \
    float n##f(float x, float y) { return (float)n(x, y); } \
    long double n##l(long double x, long double y) { return n((double)x, (double)y); }

VIA_DOUBLE1(acos)
VIA_DOUBLE1(asin)
VIA_DOUBLE1(atan)
VIA_DOUBLE2(atan2)
VIA_DOUBLE1(cos)
VIA_DOUBLE1(sin)
VIA_DOUBLE1(tan)
VIA_DOUBLE1(acosh)
VIA_DOUBLE1(asinh)
VIA_DOUBLE1(atanh)
VIA_DOUBLE1(cosh)
VIA_DOUBLE1(sinh)
VIA_DOUBLE1(tanh)
VIA_DOUBLE1(exp)
VIA_DOUBLE1(exp2)
VIA_DOUBLE1(expm1)
VIA_DOUBLE1(log)
VIA_DOUBLE1(log10)
VIA_DOUBLE1(log1p)
VIA_DOUBLE1(log2)
VIA_DOUBLE1(cbrt)
VIA_DOUBLE2(hypot)
VIA_DOUBLE2(pow)
VIA_DOUBLE1(erf)
VIA_DOUBLE1(erfc)
VIA_DOUBLE1(lgamma)
VIA_DOUBLE1(tgamma)

/* float versions of the exact functions; these are exact too */

float sqrtf(float x) { return (float)sqrtl(x); }
float fabsf(float x) { return (float)fabsl(x); }
float ceilf(float x) { return (float)ceill(x); }
float floorf(float x) { return (float)floorl(x); }
float fmodf(float x, float y) { return (float)fmodl(x, y); }
float frexpf(float x, int *e) { return (float)frexpl(x, e); }
float ldexpf(float x, int n) { return (float)ldexpl(x, n); }
float rintf(float x) { return (float)rintl(x); }
float nearbyintf(float x) { return (float)rintl(x); }
float truncf(float x) { return (float)truncl(x); }
float roundf(float x) { return (float)roundl(x); }
long lrintf(float x) { return lrintl(x); }
long long llrintf(float x) { return llrintl(x); }
long lroundf(float x) { return lroundl(x); }
long long llroundf(float x) { return llroundl(x); }
float scalbnf(float x, int n) { return (float)ldexpl(x, n); }
float scalblnf(float x, long n) { return (float)scalblnl(x, n); }
int ilogbf(float x) { return ilogbl(x); }
float logbf(float x) { return (float)logbl(x); }
float copysignf(float x, float y) { return (float)copysignl(x, y); }
float remquof(float x, float y, int *q) { return (float)remquol(x, y, q); }
float remainderf(float x, float y) { return (float)remainderl(x, y); }
float fdimf(float x, float y) { return (float)fdiml(x, y); }
float fmaxf(float x, float y) { return (float)fmaxl(x, y); }
float fminf(float x, float y) { return (float)fminl(x, y); }
float fmaf(float x, float y, float z) { return (float)fmal(x, y, z); }
float nanf(const char *s) { (void)s; return __builtin_nanf(""); }

float modff(float x, float *ip)
{
    long double i, f = modfl(x, &i);
    *ip = (float)i;
    return (float)f;
}
