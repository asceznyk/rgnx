#include <rgx_core.h>

static void
test_sock_ntop_ipv4_with_port(void)
{
  struct sockaddr_in sin = {0};
  u_char text[64] = {0};
  sin.sin_family = AF_INET;
  sin.sin_port = htons(8080);
  inet_pton(AF_INET, "192.168.1.10", &sin.sin_addr);
  size_t n = rgx_sock_ntop(
    (struct sockaddr *)&sin, sizeof(sin), text, sizeof(text), 1
  );
  assert(strcmp((char *)text, "192.168.1.10:8080") == 0);
  assert(n == strlen("192.168.1.10:8080"));
  puts("test_sock_ntop_ipv4_with_port: SUCCESS");
}

static void
test_sock_ntop_ipv4_without_port(void)
{
  struct sockaddr_in sin = {0};
  u_char text[64] = {0};
  sin.sin_family = AF_INET;
  sin.sin_port = htons(8080);
  inet_pton(AF_INET, "192.168.1.10", &sin.sin_addr);
  size_t n = rgx_sock_ntop(
    (struct sockaddr *)&sin, sizeof(sin), text, sizeof(text), 0
  );
  assert(strcmp((char *)text, "192.168.1.10") == 0);
  assert(n == strlen("192.168.1.10"));
  puts("test_sock_ntop_ipv4_without_port: SUCCESS");
}

static void
test_sock_ntop_ipv4_loopback(void)
{
  struct sockaddr_in sin = {0};
  u_char text[64] = {0};
  sin.sin_family = AF_INET;
  inet_pton(AF_INET, "127.0.0.1", &sin.sin_addr);
  size_t n = rgx_sock_ntop(
    (struct sockaddr *)&sin, sizeof(sin), text, sizeof(text), 0
  );
  assert(strcmp((char *)text, "127.0.0.1") == 0);
  assert(n == strlen("127.0.0.1"));
  puts("test_sock_ntop_ipv4_loopback: SUCCESS");
}

static void
test_sock_ntop_ipv4_max_address(void)
{
  struct sockaddr_in sin = {0};
  u_char text[64] = {0};
  sin.sin_family = AF_INET;
  sin.sin_port = htons(65535);
  inet_pton(AF_INET, "255.255.255.255", &sin.sin_addr);
  size_t n = rgx_sock_ntop(
    (struct sockaddr *)&sin, sizeof(sin), text, sizeof(text), 1
  );
  assert(strcmp((char *)text, "255.255.255.255:65535") == 0);
  assert(n == strlen("255.255.255.255:65535"));
  puts("test_sock_ntop_ipv4_max_address: SUCCESS");
}

static void
test_sock_ntop_ipv4_zero_port_flag(void)
{
  struct sockaddr_in sin = {0};
  u_char text[64] = {0};
  sin.sin_family = AF_INET;
  sin.sin_port = htons(8080);
  inet_pton(AF_INET, "10.0.0.1", &sin.sin_addr);
  size_t n = rgx_sock_ntop(
    (struct sockaddr *)&sin, sizeof(sin), text, sizeof(text), 0
  );
  assert(strcmp((char *)text, "10.0.0.1") == 0);
  assert(n == strlen("10.0.0.1"));
  puts("test_sock_ntop_ipv4_zero_port_flag: SUCCESS");
}

static void
test_sock_ntop_ipv4_truncated_buffer(void)
{
  struct sockaddr_in sin = {0};
  u_char text[8] = {0};
  sin.sin_family = AF_INET;
  inet_pton(AF_INET, "192.168.1.10", &sin.sin_addr);
  size_t n = rgx_sock_ntop(
    (struct sockaddr *)&sin, sizeof(sin), text, sizeof(text), 0
  );
  assert(n == strlen("192.168.1.10"));
  assert(strcmp((char *)text, "192.168") == 0);
  puts("test_sock_ntop_ipv4_truncated_buffer: SUCCESS");
}

static void
test_sock_ntop_unsupported_family(void)
{
  struct sockaddr sa = {0};
  u_char text[64] = {0};
  sa.sa_family = AF_UNIX;
  size_t n = rgx_sock_ntop(&sa, sizeof(sa), text, sizeof(text), 0);
  assert(n == 0);
  puts("test_sock_ntop_unsupported_family: SUCCESS");
}

int
main(void)
{
  test_sock_ntop_ipv4_with_port();
  test_sock_ntop_ipv4_without_port();
  test_sock_ntop_ipv4_loopback();
  test_sock_ntop_ipv4_max_address();
  test_sock_ntop_ipv4_zero_port_flag();
  test_sock_ntop_ipv4_truncated_buffer();
  test_sock_ntop_unsupported_family();
  puts("main: All sock_ntop tests passed!");
  return 0;
}

