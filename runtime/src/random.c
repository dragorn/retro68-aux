/*
 * getrandom()/getentropy() for A/UX, which has no kernel random device.
 *
 * The generator is seeded once per process (and again after fork) from:
 *   - the seed file /etc/random-seed (AUX_RANDOM_SEED overrides the path),
 *     rewritten after every seeding so the next process starts elsewhere;
 *   - timing jitter: how long short, data-dependent loops take, and how many
 *     spins pass before gettimeofday() moves on;
 *   - process state: pid, ppid, uids, times, stack and heap addresses.
 * Output blocks are SHA-256(key, counter); the key is replaced after every
 * call so earlier output can't be recomputed from a later state.
 *
 * The seed file is the main source of strength across boots; on a fresh
 * install, give it some entropy first (see the README).
 */
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/random.h>
#include <time.h>
#include <unistd.h>

#define SEED_FILE "/etc/random-seed"
#define SEED_SIZE 64

/* ---- SHA-256 ---- */

struct sha256
{
    uint32_t h[8];
    uint64_t len;
    unsigned char buf[64];
    unsigned n;
};

static const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static void sha256_block(struct sha256 *s, const unsigned char *p)
{
    uint32_t w[64], a, b, c, d, e, f, g, h;
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 |
               (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
    for (int i = 16; i < 64; i++)
    {
        uint32_t s0 = ROR(w[i - 15], 7) ^ ROR(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = ROR(w[i - 2], 17) ^ ROR(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    a = s->h[0]; b = s->h[1]; c = s->h[2]; d = s->h[3];
    e = s->h[4]; f = s->h[5]; g = s->h[6]; h = s->h[7];
    for (int i = 0; i < 64; i++)
    {
        uint32_t t1 = h + (ROR(e, 6) ^ ROR(e, 11) ^ ROR(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
        uint32_t t2 = (ROR(a, 2) ^ ROR(a, 13) ^ ROR(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }
    s->h[0] += a; s->h[1] += b; s->h[2] += c; s->h[3] += d;
    s->h[4] += e; s->h[5] += f; s->h[6] += g; s->h[7] += h;
}

static void sha256_init(struct sha256 *s)
{
    static const uint32_t iv[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19,
    };
    memcpy(s->h, iv, sizeof iv);
    s->len = 0;
    s->n = 0;
}

static void sha256_add(struct sha256 *s, const void *data, size_t len)
{
    const unsigned char *p = data;
    s->len += len;
    while (len--)
    {
        s->buf[s->n++] = *p++;
        if (s->n == 64)
        {
            sha256_block(s, s->buf);
            s->n = 0;
        }
    }
}

static void sha256_done(struct sha256 *s, unsigned char out[32])
{
    uint64_t bits = s->len * 8;
    unsigned char pad = 0x80;
    sha256_add(s, &pad, 1);
    pad = 0;
    while (s->n != 56)
        sha256_add(s, &pad, 1);
    unsigned char l[8];
    for (int i = 0; i < 8; i++)
        l[i] = (unsigned char)(bits >> (56 - 8 * i));
    sha256_add(s, l, 8);
    for (int i = 0; i < 8; i++)
    {
        out[4 * i] = (unsigned char)(s->h[i] >> 24);
        out[4 * i + 1] = (unsigned char)(s->h[i] >> 16);
        out[4 * i + 2] = (unsigned char)(s->h[i] >> 8);
        out[4 * i + 3] = (unsigned char)s->h[i];
    }
}

/* ---- entropy gathering ---- */

static unsigned char key[32];
static uint32_t counter;
static pid_t seeded_pid;

static const char *seed_path(void)
{
    const char *p = getenv("AUX_RANDOM_SEED");
    return p && *p ? p : SEED_FILE;
}

static void add_time(struct sha256 *s)
{
    struct timeval tv;
    struct tms t;
    gettimeofday(&tv, NULL);
    clock_t c = times(&t);
    sha256_add(s, &tv, sizeof tv);
    sha256_add(s, &c, sizeof c);
    sha256_add(s, &t, sizeof t);
}

static void add_jitter(struct sha256 *s, int rounds)
{
    volatile uint32_t x = 0x9e3779b9;
    struct timeval prev, now;
    gettimeofday(&prev, NULL);
    for (int r = 0; r < rounds; r++)
    {
        /* spin until the clock moves; the spin count depends on interrupt
           and scheduling timing */
        uint32_t spins = 0;
        do
        {
            x = x * 1103515245u + 12345u + spins;
            spins++;
            gettimeofday(&now, NULL);
        } while (now.tv_usec == prev.tv_usec && now.tv_sec == prev.tv_sec && spins < 200000);

        /* then a data-dependent amount of work, timed */
        uint32_t work = (x >> 24) + 16;
        for (uint32_t i = 0; i < work; i++)
            x ^= (x << 5) + (x >> 3) + i;
        struct timeval after;
        gettimeofday(&after, NULL);

        uint32_t sample[4] = { spins, (uint32_t)now.tv_usec, (uint32_t)after.tv_usec, x };
        sha256_add(s, sample, sizeof sample);
        prev = after;
    }
}

static void reseed(void)
{
    struct sha256 s;
    sha256_init(&s);
    sha256_add(&s, key, sizeof key);

    unsigned char file[SEED_SIZE];
    int fd = open(seed_path(), O_RDONLY);
    if (fd >= 0)
    {
        ssize_t n = read(fd, file, sizeof file);
        if (n > 0)
            sha256_add(&s, file, (size_t)n);
        close(fd);
    }

    pid_t ids[4] = { getpid(), getppid(), (pid_t)getuid(), (pid_t)geteuid() };
    sha256_add(&s, ids, sizeof ids);
    void *addrs[3] = { &s, malloc(1), (void *)&reseed };
    sha256_add(&s, addrs, sizeof addrs);
    free(addrs[1]);
    add_time(&s);
    /* the first seeding of the program does more work than a re-seed after fork */
    add_jitter(&s, seeded_pid ? 16 : 64);
    add_time(&s);
    sha256_done(&s, key);
    seeded_pid = getpid();
    counter = 0;

    /* leave a different seed for the next process */
    sha256_init(&s);
    sha256_add(&s, key, sizeof key);
    sha256_add(&s, "next seed", 9);
    unsigned char next[32];
    sha256_done(&s, next);
    fd = open(seed_path(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd >= 0)
    {
        (void)write(fd, next, sizeof next);
        close(fd);
    }
}

ssize_t getrandom(void *buf, size_t len, unsigned int flags)
{
    (void)flags;
    if (seeded_pid != getpid())
        reseed();

    unsigned char *out = buf;
    size_t left = len;
    while (left)
    {
        struct sha256 s;
        unsigned char block[32];
        sha256_init(&s);
        sha256_add(&s, key, sizeof key);
        sha256_add(&s, &counter, sizeof counter);
        counter++;
        sha256_done(&s, block);
        size_t n = left < sizeof block ? left : sizeof block;
        memcpy(out, block, n);
        out += n;
        left -= n;
    }

    /* forward secrecy: replace the key */
    struct sha256 s;
    sha256_init(&s);
    sha256_add(&s, key, sizeof key);
    sha256_add(&s, "rekey", 5);
    sha256_done(&s, key);
    return (ssize_t)len;
}

int getentropy(void *buf, size_t len)
{
    if (len > 256)
    {
        errno = EIO;
        return -1;
    }
    getrandom(buf, len, 0);
    return 0;
}
