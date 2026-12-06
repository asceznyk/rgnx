#include <rgx_core.h>

static void
test_read_conf_file()
{
  char cpath[] = "/tmp/rgnx-test-XXXXXX";
  int fd = mkstemp(cpath);
  assert(fd != -1);
  const char *content =
    "worker_processes 4;\n"
    "events {\n"
    "  worker_connections 1024;\n"
    "}\n"
    "http {\n"
    "  server {\n"
    "    listen 6969;\n"
    "    location / {\n"
    "      root /var/www/html;\n"
    "    }\n"
    "  }\n"
    "}\n";
  size_t len = strlen(content);
  ssize_t written = write(fd, content, len);
  assert(written == (ssize_t) len);
  assert(close(fd) == 0);
  rgx_str_t path = {
    .data = (u_char *) cpath,
    .len = rgx_strlen(cpath)
  };
  rgx_arena_t *arena = rgx_arena_create(RGX_ARENA_BLOCK_SIZE);
  assert(arena != NULL);
  rgx_array_t *args = rgx_array_create(arena, 10, sizeof(rgx_str_t));
  assert(args != NULL);
  rgx_conf_t conf = {
    .ctx = NULL,
    .args = args,
    .conf_file = NULL,
    .arena = arena
  };
  rgx_conf_parse(&conf, &path);
  rgx_uint_t i;
  rgx_str_t *elts = conf.args->elts;
  rgx_log_info("test_read_conf_file: nelts = %zu", conf.args->nelts);
  for (i = 0; i < conf.args->nelts; i++) {
    rgx_str_t w = elts[i];
    rgx_log_info("test_read_conf_file: w = %.*s", (int) w.len, w.data);
  }
  unlink(cpath);
  rgx_arena_destroy(arena);
}

int
main(void)
{
  test_read_conf_file();
  return 0;
}
