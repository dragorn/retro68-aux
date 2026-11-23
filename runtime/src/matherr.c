/* C99 error handling for A/UX's SVID libm.  libm calls matherr() on every
   error and, when it returns 0, writes "name: DOMAIN error" to stderr and
   sets errno.  gcc links programs with --wrap=matherr (except with -svid):
   a program's own matherr still runs first and keeps control by returning
   nonzero; otherwise the result becomes the C99 one (NaN or an infinity),
   errno is set and nothing is printed. */
#include <errno.h>
#include <math.h>
#include <string.h>

/* struct exception, which A/UX only declares without _POSIX_SOURCE */
struct aux_exception
{
    int type;
    char *name;
    double arg1;
    double arg2;
    double retval;
};

enum
{
    AUX_DOMAIN = 1,
    AUX_SING,
    AUX_OVERFLOW,
    AUX_UNDERFLOW,
    AUX_TLOSS,
    AUX_PLOSS
};

int __real_matherr(struct aux_exception *e);

static int is_odd_integer(double y)
{
    return y == trunc(y) && fmod(y, 2.0) != 0;
}

/* the C99 result, setting errno */
static double c99_result(const struct aux_exception *e)
{
    const char *n = e->name;
    double x = e->arg1, y = e->arg2;

    /* poles at 0; libm calls log(0) an overflow, and yn's x is arg2 */
    if (((!strcmp(n, "log") || !strcmp(n, "y0") || !strcmp(n, "y1")) && x == 0) ||
        (!strcmp(n, "yn") && y == 0))
    {
        errno = ERANGE;
        return -HUGE_VALL;
    }

    switch (e->type)
    {
    case AUX_DOMAIN:
    case AUX_SING:
        if (!strcmp(n, "pow") && x == 0)
        {
            if (y == 0)
                return 1;
            errno = ERANGE;
            return signbit(x) && is_odd_integer(y) ? -HUGE_VALL : HUGE_VALL;
        }
        if (!strcmp(n, "atan2") && x == 0 && y == 0)
            return signbit(y) ? copysign(M_PI, x) : copysign(0.0, x);
        if (!strcmp(n, "gamma") && x <= 0 && x == trunc(x))
        {
            errno = ERANGE;
            return HUGE_VALL;
        }
        if (e->type == AUX_SING)
        {
            errno = ERANGE;
            return e->retval < 0 ? -HUGE_VALL : HUGE_VALL;
        }
        errno = EDOM;
        return NAN;
    case AUX_OVERFLOW:
        errno = ERANGE;
        return e->retval < 0 ? -HUGE_VALL : HUGE_VALL;
    default:
        /* underflow and loss of significance keep libm's result */
        errno = ERANGE;
        return e->retval;
    }
}

int __wrap_matherr(struct aux_exception *e)
{
    double proposed = e->retval;

    if (__real_matherr(e))
        return 1;
    /* a matherr that changed the result but returned 0 keeps its result */
    if (e->retval == proposed || (isnan(e->retval) && isnan(proposed)))
        e->retval = c99_result(e);
    else
        c99_result(e);
    return 1;
}
