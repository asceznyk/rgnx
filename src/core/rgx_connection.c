#include <rgx_core.h>

rgx_listening_t *
rgx_create_listening(
  rgx_conf_state_t *conf, struct sockaddr *sockaddr, socklen_t socklen
)
{
  rgx_listening_t *ls;
  struct sockaddr *salocal;
  size_t len;
  u_char text[RGX_SOCKADDR_STRLEN];
  ls = rgx_array_push(&conf->cycle->ls);
  if (ls == NULL)
    return NULL;
  rgx_memzero(ls, sizeof(rgx_listening_t));
  salocal = rgx_arena_alloc(conf->arena, socklen);
  if (salocal == NULL)
    return NULL;
  rgx_memcpy(salocal, sockaddr, socklen);
  ls->sockaddr = salocal;
  ls->socklen = socklen;
  len = rgx_sock_ntop(salocal, socklen, text, RGX_SOCKADDR_STRLEN, 1);
  ls->addr_text.len = len;
  switch (ls->sockaddr->sa_family) {
    case AF_INET:
      ls->addr_text_max_len = RGX_INET_ADDRSTRLEN;
      break;
    default:
      ls->addr_text_max_len = RGX_SOCKADDR_STRLEN;
  }
  rgx_memcpy(ls->addr_text.data, text, len);
  ls->fd = -1;
  ls->type = SOCK_STREAM;
  ls->backlog = RGX_LISTEN_BACKLOG;
  return ls;
}


