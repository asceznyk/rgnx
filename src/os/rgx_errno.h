#ifndef RGX_ERRNO_H
#define RGX_ERRNO_H

#include <rgx_core.h>

typedef int rgx_err_t;

#define RGX_EADDRINUSE EADDRINUSE
#define RGX_EAGAIN EAGAIN

#define rgx_errno errno
#define rgx_socket_errno errno

#endif

