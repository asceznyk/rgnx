#include <rgx_core.h>

static void
init_listening_test(
  rgx_arena_t **arena, rgx_cycle_t *cycle, rgx_conf_state_t *conf
)
{
  *arena = rgx_arena_create(RGX_ARENA_BLOCK_SIZE);
  assert(*arena != NULL);
  rgx_memzero(cycle, sizeof(rgx_cycle_t));
  rgx_memzero(conf, sizeof(rgx_conf_state_t));
  conf->arena = *arena;
  conf->cycle = cycle;
  assert(rgx_array_init(&cycle->listening, *arena, 10, sizeof(rgx_listening_t)) == RGX_OK);
}

static void
test_create_listening_ipv4(void)
{
  rgx_arena_t *arena;
  rgx_cycle_t cycle;
  rgx_conf_state_t conf;
  init_listening_test(&arena, &cycle, &conf);
  struct sockaddr_in sin = {0};
  sin.sin_family = AF_INET;
  sin.sin_port = htons(8080);
  assert(inet_pton(AF_INET, "127.0.0.1", &sin.sin_addr) == 1);
  rgx_listening_t *ls = rgx_create_listening(
    &conf, (struct sockaddr *) &sin, sizeof(sin)
  );
  assert(ls != NULL);
  assert(cycle.listening.nelts == 1);
  assert(ls->sockaddr != (struct sockaddr *) &sin);
  assert(ls->socklen == sizeof(sin));
  assert(ls->sockaddr->sa_family == AF_INET);
  struct sockaddr_in *actual = (struct sockaddr_in *) ls->sockaddr;
  assert(actual->sin_family == AF_INET);
  assert(actual->sin_port == htons(8080));
  assert(actual->sin_addr.s_addr == sin.sin_addr.s_addr);
  assert(ls->addr_text.len == strlen("127.0.0.1:8080"));
  assert(memcmp(ls->addr_text.data, "127.0.0.1:8080", ls->addr_text.len) == 0);
  assert(ls->addr_text_max_len == RGX_INET_ADDRSTRLEN);
  assert(ls->fd == -1);
  assert(ls->type == SOCK_STREAM);
  assert(ls->backlog == RGX_LISTEN_BACKLOG);
  rgx_arena_destroy(arena);
  puts("test_create_listening_ipv4: SUCCESS");
}

static void
test_create_listening_multiple(void)
{
  rgx_arena_t *arena;
  rgx_cycle_t cycle;
  rgx_conf_state_t conf;
  init_listening_test(&arena, &cycle, &conf);
  struct sockaddr_in sin1 = {0};
  sin1.sin_family = AF_INET;
  sin1.sin_port = htons(8080);
  assert(inet_pton(AF_INET, "127.0.0.1", &sin1.sin_addr) == 1);
  struct sockaddr_in sin2 = {0};
  sin2.sin_family = AF_INET;
  sin2.sin_port = htons(9090);
  assert(inet_pton(AF_INET, "192.168.1.1", &sin2.sin_addr) == 1);
  rgx_listening_t *ls1 = rgx_create_listening(&conf, (struct sockaddr *) &sin1, sizeof(sin1));
  rgx_listening_t *ls2 = rgx_create_listening(&conf, (struct sockaddr *) &sin2, sizeof(sin2));
  assert(ls1 != NULL);
  assert(ls2 != NULL);
  assert(cycle.listening.nelts == 2);
  assert(ls1 != ls2);
  assert(ls1->sockaddr != ls2->sockaddr);
  assert(ls1->socklen == sizeof(sin1));
  assert(ls2->socklen == sizeof(sin2));
  assert(memcmp(ls1->addr_text.data, "127.0.0.1:8080", ls1->addr_text.len) == 0);
  assert(memcmp(ls2->addr_text.data, "192.168.1.1:9090", ls2->addr_text.len) == 0);
  rgx_arena_destroy(arena);
  puts("test_create_listening_multiple: SUCCESS");
}

static void
test_create_listening_array_growth(void)
{
  rgx_arena_t *arena;
  rgx_cycle_t cycle;
  rgx_conf_state_t conf;
  init_listening_test(&arena, &cycle, &conf);
  struct sockaddr_in sin = {0};
  sin.sin_family = AF_INET;
  sin.sin_port = htons(8080);
  assert(inet_pton(AF_INET, "127.0.0.1", &sin.sin_addr) == 1);
  for (rgx_uint_t i = 0; i < 5; i++) {
    sin.sin_port = htons(8080 + i);
    assert(rgx_create_listening(&conf, (struct sockaddr *) &sin, sizeof(sin)) != NULL);
  }
  assert(cycle.listening.nelts == 5);
  assert(cycle.listening.nalloc >= 5);
  rgx_listening_t *ls = cycle.listening.elts;
  for (rgx_uint_t i = 0; i < 5; i++) {
    assert(ls[i].socklen == sizeof(sin));
    assert(ls[i].type == SOCK_STREAM);
    assert(ls[i].fd == -1);
    assert(ls[i].backlog == RGX_LISTEN_BACKLOG);
  }
  rgx_arena_destroy(arena);
  puts("test_create_listening_array_growth: SUCCESS");
}

static void
test_open_listening_socket(void)
{
  rgx_arena_t *arena;
  rgx_cycle_t cycle;
  rgx_conf_state_t conf;
  init_listening_test(&arena, &cycle, &conf);
  struct sockaddr_in sin = {0};
  sin.sin_family = AF_INET;
  sin.sin_port = htons(0);
  assert(inet_pton(AF_INET, "127.0.0.1", &sin.sin_addr) == 1);
  rgx_listening_t *ls = rgx_create_listening(
    &conf, (struct sockaddr *) &sin, sizeof(sin)
  );
  assert(ls != NULL);
  rgx_log_debug("test_open_listening_socket: ls = %p", ls);
  assert(rgx_open_listening_sockets(&cycle) == RGX_OK);
  assert(ls->listen == 1);
  assert(ls->fd != -1);
  int flags = fcntl(ls->fd, F_GETFL);
  assert(flags != -1);
  assert(flags & O_NONBLOCK);
  int reuseaddr = 0;
  socklen_t optlen = sizeof(reuseaddr);
  assert(getsockopt(ls->fd, SOL_SOCKET, SO_REUSEADDR, &reuseaddr, &optlen) == 0);
  assert(reuseaddr == 1);
  int accepting = 0;
  optlen = sizeof(accepting);
  assert(getsockopt(ls->fd, SOL_SOCKET, SO_ACCEPTCONN, &accepting, &optlen) == 0);
  assert(accepting == 1);
  struct sockaddr_in actual = {0};
  socklen_t addrlen = sizeof(actual);
  assert(getsockname(ls->fd, (struct sockaddr *) &actual, &addrlen) == 0);
  assert(actual.sin_family == AF_INET);
  assert(ntohs(actual.sin_port) != 0);
  close(ls->fd);
  rgx_arena_destroy(arena);
  puts("test_open_listening_socket: SUCCESS");
}

static void
test_open_listening_multiple_sockets(void)
{
  rgx_arena_t *arena;
  rgx_cycle_t cycle;
  rgx_conf_state_t conf;
  init_listening_test(&arena, &cycle, &conf);
  struct sockaddr_in sin = {0};
  sin.sin_family = AF_INET;
  sin.sin_port = htons(0);
  assert(inet_pton(AF_INET, "127.0.0.1", &sin.sin_addr) == 1);
  rgx_listening_t *ls1 = rgx_create_listening(
    &conf, (struct sockaddr *) &sin, sizeof(sin)
  );
  rgx_listening_t *ls2 = rgx_create_listening(
    &conf, (struct sockaddr *) &sin, sizeof(sin)
  );
  assert(ls1 != NULL);
  assert(ls2 != NULL);
  assert(rgx_open_listening_sockets(&cycle) == RGX_OK);
  assert(ls1->fd != -1);
  assert(ls2->fd != -1);
  assert(ls1->fd != ls2->fd);
  assert(ls1->listen == 1);
  assert(ls2->listen == 1);
  struct sockaddr_in addr1 = {0};
  struct sockaddr_in addr2 = {0};
  socklen_t len1 = sizeof(addr1);
  socklen_t len2 = sizeof(addr2);
  assert(getsockname(ls1->fd, (struct sockaddr *) &addr1, &len1) == 0);
  assert(getsockname(ls2->fd, (struct sockaddr *) &addr2, &len2) == 0);
  assert(ntohs(addr1.sin_port) != 0);
  assert(ntohs(addr2.sin_port) != 0);
  assert(ntohs(addr1.sin_port) != ntohs(addr2.sin_port));
  close(ls1->fd);
  close(ls2->fd);
  rgx_arena_destroy(arena);
  puts("test_open_listening_multiple_sockets: SUCCESS");
}

int
main(void)
{
  test_create_listening_ipv4();
  test_create_listening_multiple();
  test_create_listening_array_growth();
  test_open_listening_socket();
  test_open_listening_multiple_sockets();
  puts("main: All listening tests passed!");
  return 0;
}

