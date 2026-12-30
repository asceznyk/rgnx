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
  assert(rgx_array_init(&cycle->listening, *arena, 1, sizeof(rgx_listening_t)) == RGX_OK);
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

int
main(void)
{
  test_create_listening_ipv4();
  test_create_listening_multiple();
  test_create_listening_array_growth();
  puts("main: All listening tests passed!");
  return 0;
}

