/* getaddrinfo() and getnameinfo() for A/UX, IPv4 only, on the 4.3BSD resolver */
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const struct in6_addr in6addr_any = IN6ADDR_ANY_INIT;
const struct in6_addr in6addr_loopback = IN6ADDR_LOOPBACK_INIT;

static int lookup_port(const char *service, int socktype, int flags, unsigned short *port)
{
    if (!service || !*service)
    {
        *port = 0;
        return 0;
    }
    char *end;
    unsigned long v = strtoul(service, &end, 10);
    if (!*end)
    {
        if (v > 65535)
            return EAI_SERVICE;
        *port = htons((unsigned short)v);
        return 0;
    }
    if (flags & AI_NUMERICSERV)
        return EAI_NONAME;
    struct servent *se = getservbyname(service, socktype == SOCK_DGRAM ? "udp" : "tcp");
    if (!se)
        return EAI_SERVICE;
    *port = (unsigned short)se->s_port;
    return 0;
}

static struct addrinfo *new_ai(struct in_addr addr, unsigned short port, int socktype,
                               int protocol, const char *canon)
{
    struct addrinfo *ai = calloc(1, sizeof(*ai) + sizeof(struct sockaddr_in));
    if (!ai)
        return NULL;
    struct sockaddr_in *sin = (struct sockaddr_in *)(ai + 1);
    sin->sin_family = AF_INET;
    sin->sin_port = port;
    sin->sin_addr = addr;
    ai->ai_family = AF_INET;
    ai->ai_socktype = socktype;
    ai->ai_protocol = protocol;
    ai->ai_addrlen = sizeof(*sin);
    ai->ai_addr = (struct sockaddr *)sin;
    if (canon && !(ai->ai_canonname = strdup(canon)))
    {
        free(ai);
        return NULL;
    }
    return ai;
}

int getaddrinfo(const char *node, const char *service, const struct addrinfo *hints,
                struct addrinfo **res)
{
    int flags = hints ? hints->ai_flags : 0;
    int family = hints ? hints->ai_family : AF_UNSPEC;
    int socktype = hints ? hints->ai_socktype : 0;
    int protocol = hints ? hints->ai_protocol : 0;

    *res = NULL;
    if (!node && !service)
        return EAI_NONAME;
    if (family != AF_UNSPEC && family != AF_INET)
        return EAI_FAMILY;
    if (socktype != 0 && socktype != SOCK_STREAM && socktype != SOCK_DGRAM && socktype != SOCK_RAW)
        return EAI_SOCKTYPE;

    unsigned short port;
    int err = lookup_port(service, socktype, flags, &port);
    if (err)
        return err;

    struct in_addr addrs[16];
    int naddr = 0;
    const char *canon = NULL;
    if (!node)
    {
        addrs[0].s_addr = htonl(flags & AI_PASSIVE ? INADDR_ANY : INADDR_LOOPBACK);
        naddr = 1;
    }
    else if (inet_aton(node, &addrs[0]))
    {
        naddr = 1;
        canon = node;
    }
    else if (flags & AI_NUMERICHOST)
        return EAI_NONAME;
    else
    {
        struct hostent *he = gethostbyname(node);
        if (!he)
            return h_errno == TRY_AGAIN ? EAI_AGAIN : EAI_NONAME;
        if (he->h_addrtype != AF_INET || he->h_length != 4)
            return EAI_FAMILY;
        for (; he->h_addr_list[naddr] && naddr < 16; naddr++)
            memcpy(&addrs[naddr], he->h_addr_list[naddr], 4);
        canon = he->h_name;
    }
    if (!(flags & AI_CANONNAME))
        canon = NULL;

    static const int types[][2] = {
        { SOCK_STREAM, IPPROTO_TCP }, { SOCK_DGRAM, IPPROTO_UDP }, { SOCK_RAW, 0 }
    };
    struct addrinfo **tail = res;
    for (int a = 0; a < naddr; a++)
        for (int t = 0; t < 3; t++)
        {
            if (socktype ? socktype != types[t][0] : types[t][0] == SOCK_RAW)
                continue;
            struct addrinfo *ai = new_ai(addrs[a], port, types[t][0],
                                         protocol ? protocol : types[t][1], canon);
            if (!ai)
            {
                freeaddrinfo(*res);
                *res = NULL;
                return EAI_MEMORY;
            }
            canon = NULL;
            *tail = ai;
            tail = &ai->ai_next;
        }
    return 0;
}

void freeaddrinfo(struct addrinfo *ai)
{
    while (ai)
    {
        struct addrinfo *next = ai->ai_next;
        free(ai->ai_canonname);
        free(ai);
        ai = next;
    }
}

const char *gai_strerror(int err)
{
    switch (err)
    {
        case 0: return "Success";
        case EAI_AGAIN: return "Temporary failure in name resolution";
        case EAI_BADFLAGS: return "Bad value for ai_flags";
        case EAI_FAIL: return "Non-recoverable failure in name resolution";
        case EAI_FAMILY: return "ai_family not supported";
        case EAI_MEMORY: return "Memory allocation failure";
        case EAI_NONAME: return "Name or service not known";
        case EAI_SERVICE: return "Servname not supported for ai_socktype";
        case EAI_SOCKTYPE: return "ai_socktype not supported";
        case EAI_SYSTEM: return "System error";
        case EAI_OVERFLOW: return "Argument buffer overflow";
        default: return "Unknown error";
    }
}

int getnameinfo(const struct sockaddr *sa, socklen_t salen, char *host, socklen_t hostlen,
                char *serv, socklen_t servlen, int flags)
{
    if (sa->sa_family != AF_INET)
        return EAI_FAMILY;
    if (salen < (socklen_t)sizeof(struct sockaddr_in))
        return EAI_FAIL;
    const struct sockaddr_in *sin = (const struct sockaddr_in *)sa;

    if (host && hostlen)
    {
        struct hostent *he = NULL;
        if (!(flags & NI_NUMERICHOST))
            he = gethostbyaddr(&sin->sin_addr, 4, AF_INET);
        if (he)
        {
            if (strlen(he->h_name) >= (size_t)hostlen)
                return EAI_OVERFLOW;
            strcpy(host, he->h_name);
            if (flags & NI_NOFQDN)
            {
                char *dot = strchr(host, '.');
                if (dot)
                    *dot = 0;
            }
        }
        else if (flags & NI_NAMEREQD)
            return EAI_NONAME;
        else if (!inet_ntop(AF_INET, &sin->sin_addr, host, (size_t)hostlen))
            return EAI_OVERFLOW;
    }

    if (serv && servlen)
    {
        struct servent *se = NULL;
        if (!(flags & NI_NUMERICSERV))
            se = getservbyport(sin->sin_port, flags & NI_DGRAM ? "udp" : "tcp");
        int n = se ? snprintf(serv, (size_t)servlen, "%s", se->s_name)
                   : snprintf(serv, (size_t)servlen, "%u", ntohs(sin->sin_port));
        if (n < 0 || n >= (int)servlen)
            return EAI_OVERFLOW;
    }
    return 0;
}
