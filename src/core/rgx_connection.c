#include <rgx_core.h>

rgx_listening_t *
rgx_create_listening(
  rgx_conf_state_t *conf, struct sockaddr *sockaddr, socklen_t socklen
)
{
  rgx_listening_t *lsock;
  struct sockaddr *salocal;
  size_t len;
  u_char text[RGX_SOCKADDR_STRLEN];
  lsock = rgx_array_push(&conf->cycle->listening);
  if (lsock == NULL)
    return NULL;
  rgx_memzero(lsock, sizeof(rgx_listening_t));
  salocal = rgx_arena_alloc(conf->arena, socklen);
  if (salocal == NULL)
    return NULL;
  rgx_memcpy(salocal, sockaddr, socklen);
  lsock->sockaddr = salocal;
  lsock->socklen = socklen;
  len = rgx_sock_ntop(salocal, socklen, text, RGX_SOCKADDR_STRLEN, 1);
  lsock->addr_text.len = len;
  switch (lsock->sockaddr->sa_family) {
    case AF_INET:
      lsock->addr_text_max_len = RGX_INET_ADDRSTRLEN;
      break;
    default:
      lsock->addr_text_max_len = RGX_SOCKADDR_STRLEN;
  }
  lsock->addr_text.data = rgx_arena_alloc(conf->arena, len);
  if (lsock->addr_text.data == NULL)
    return NULL;
  rgx_memcpy(lsock->addr_text.data, text, len);
  lsock->fd = -1;
  lsock->type = SOCK_STREAM;
  lsock->backlog = RGX_LISTEN_BACKLOG;
  return lsock;
}

rgx_int_t
rgx_open_listening_sockets(rgx_cycle_t *cycle)
{
  int reuseaddr, reuseport, sockfd, setopt;
  rgx_uint_t i, tries, failed;
  rgx_listening_t *listenfds;
  rgx_err_t err;
  reuseaddr = 1;
  for (tries = 5; tries; tries--) {
    failed = 0;
    listenfds = cycle->listening.elts;
    for (i = 0; i < cycle->listening.nelts; i++) {
      if (listenfds[i].ignore)
        continue;
      if (listenfds[i].add_reuseport) {
        reuseport = 1;
        setopt = setsockopt(
          listenfds[i].fd,
          SOL_SOCKET,
          SO_REUSEPORT,
          (const void *) &reuseport,
          sizeof(int)
        );
        if (setopt == -1) {
          rgx_log_error("rgx_open_listening_sockets: SO_REUSEPORT failed!");
          return RGX_ERROR;
        }
      }
      if (listenfds[i].fd != -1)
        continue;
      sockfd = socket(
        listenfds[i].sockaddr->sa_family,
        listenfds[i].type,
        listenfds[i].protocol
      );
      if (sockfd == -1) {
        rgx_log_error(
          "rgx_open_listening_sockets: %s failed",
          listenfds[i].addr_text.data
        );
        return RGX_ERROR;
      }
      if (listenfds[i].type != SOCK_DGRAM) {
        setopt = setsockopt(
          sockfd,
          SOL_SOCKET,
          SO_REUSEADDR,
          (const void *) &reuseaddr,
          sizeof(int)
        );
        if (setopt == -1) {
          rgx_log_error("rgx_open_listening_sockets: SO_REUSEADDR failed!");
          return RGX_ERROR;
        }
      }
      if (listenfds[i].reuseport) {
        reuseport = 1;
        setopt = setsockopt(
          sockfd,
          SOL_SOCKET,
          SO_REUSEPORT,
          (const void *) &reuseport,
          sizeof(int)
        );
        if (setopt == -1) {
          rgx_log_error("rgx_open_listening_sockets: SO_REUSEPORT failed!");
          return RGX_ERROR;
        }
      }
      if (fcntl(sockfd, F_SETFL, fcntl(sockfd, F_GETFL) | O_NONBLOCK) == -1) {
        rgx_log_error(
          "rgx_open_listening_sockets: failed to open O_NONBLOCK on %s",
          listenfds[i].addr_text.data
        );
        return RGX_ERROR;
      }
      if (bind(sockfd, listenfds[i].sockaddr, listenfds[i].socklen) == -1) {
        err = rgx_socket_errno;
        if (close(sockfd) == -1)
          rgx_log_error("rgx_open_listening_sockets: close() failed");
        if (err != RGX_EADDRINUSE) {
          rgx_log_error("rgx_open_listening_sockets: bind() failed");
          return RGX_ERROR;
        }
        failed = 1;
        continue;
      }
      if (listen(sockfd, listenfds[i].backlog) == -1) {
        err = rgx_socket_errno;
        if (close(sockfd) == -1)
          rgx_log_error("rgx_open_listening_sockets: close() failed");
        if (err != RGX_EADDRINUSE) {
          rgx_log_error("rgx_open_listening_sockets: bind() failed");
          return RGX_ERROR;
        }
        failed = 1;
        continue;
      }
      listenfds[i].listen = 1;
      listenfds[i].fd = sockfd;
    }
    if (!failed)
      break;
    rgx_log_error(
      "rgx_open_listening_sockets: could not bind() trying again after 500ms"
    );
    rgx_msleep(500);
  }
  if (failed) {
    rgx_log_error("rgx_open_listening_sockets: still could not bind()");
    return RGX_ERROR;
  }
  return RGX_OK;
}


