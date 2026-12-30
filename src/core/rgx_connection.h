#ifndef RGX_CONNECTION_H
#define RGX_CONNECTION_H

#include <rgx_core.h>

#define RGX_LISTEN_BACKLOG 511

typedef struct rgx_listening_s rgx_listening_t;

typedef ssize_t (*rgx_recv_pt)(rgx_connection_t *c, u_char *buf, size_t size);
typedef ssize_t (*rgx_send_pt)(rgx_connection_t *c, u_char *buf, size_t size);

struct rgx_listening_s {
  int fd;
  struct sockaddr *sockaddr;
  socklen_t socklen;
  size_t addr_text_max_len;
  rgx_str_t addr_text;
  int type;
  int protocol;
  int backlog;
  rgx_connection_t *connection;
  unsigned listen:1;
  unsigned ignore:1;
  unsigned reuseport:1;
  unsigned add_reuseport:1;
  unsigned change_protocol:1;
};

struct rgx_connection_s {
  int fd;
  rgx_arena_t *arena;
  rgx_event_t *read;
  rgx_event_t *write;
  rgx_listening_t *listening;
  rgx_recv_pt recv;
  rgx_send_pt send;
  size_t sent;
  unsigned close:1;
};

rgx_listening_t *rgx_create_listening(
  rgx_conf_state_t *conf, struct sockaddr *sockaddr, socklen_t socklen
);

rgx_int_t rgx_open_listening_sockets(rgx_cycle_t *cycle);

#endif


