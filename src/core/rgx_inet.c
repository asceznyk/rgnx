#include <rgx_core.h>

size_t
rgx_sock_ntop(
  struct sockaddr *sockaddr,
  socklen_t socklen,
  u_char *text,
  size_t len,
  rgx_uint_t port
)
{
  u_char *p;
  size_t n;
  struct sockaddr_in *sin;
  size_t rlen;
  switch (sockaddr->sa_family) {
    case AF_INET:
      sin = (struct sockaddr_in *) sockaddr;
      p = (u_char *) &sin->sin_addr;
      if (port)
        rlen = snprintf(
          (char *)text, len, "%u.%u.%u.%u:%u",
          p[0], p[1], p[2], p[3], ntohs(sin->sin_port)
        );
      else
        rlen = snprintf(
          (char *)text, len, "%u.%u.%u.%u", p[0], p[1], p[2], p[3]
        );
      return rlen;
    default:
      return 0;
  }
}

