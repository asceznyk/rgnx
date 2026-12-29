#ifndef RGX_INET_H
#define RGX_INET_H

#include <rgx_core.h>

#define RGX_INET_ADDRSTRLEN (sizeof("255.255.255.255") - 1)

#define RGX_SOCKADDR_STRLEN (RGX_INET_ADDRSTRLEN + sizeof(":65535") - 1)

size_t rgx_sock_ntop(
  struct sockaddr *sockaddr,
  socklen_t socklen,
  u_char *text,
  size_t len,
  rgx_uint_t port
);

#endif

