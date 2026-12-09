#include <rgx_core.h>

static rgx_conf_state_t
test_conf_init(rgx_arena_t **arena)
{
  rgx_conf_state_t conf;
  *arena = rgx_arena_create(RGX_ARENA_BLOCK_SIZE);
  assert(*arena != NULL);
  rgx_array_t *args = rgx_array_create(*arena, 10, sizeof(rgx_str_t));
  assert(args != NULL);
  conf.ctx = NULL;
  conf.args = args;
  conf.conf_file = NULL;
  conf.arena = *arena;
  return conf;
}

static void
test_write_conf_file(char *path, const char *content)
{
  int fd = mkstemp(path);
  assert(fd != -1);
  size_t len = strlen(content);
  ssize_t written = write(fd, content, len);
  assert(written == (ssize_t) len);
  assert(close(fd) == 0);
}

static rgx_str_t
test_conf_path(char *path)
{
  rgx_str_t filename = {
    .data = (u_char *) path,
    .len = rgx_strlen(path)
  };
  return filename;
}

static void
test_parse_empty_file()
{
  char cpath[] = "/tmp/rgnx-test-XXXXXX";
  test_write_conf_file(cpath, "");
  rgx_str_t path = test_conf_path(cpath);
  rgx_arena_t *arena;
  rgx_conf_state_t conf = test_conf_init(&arena);
  assert(rgx_conf_parse(&conf, &path) == RGX_CONF_OK);
  unlink(cpath);
  rgx_arena_destroy(arena);
  puts("test_parse_empty_file: SUCCESS");
}

static void
test_parse_missing_file()
{
  char cpath[] = "/tmp/rgnx-test-XXXXXX";
  int fd = mkstemp(cpath);
  assert(fd != -1);
  assert(close(fd) == 0);
  assert(unlink(cpath) == 0);
  rgx_str_t path = test_conf_path(cpath);
  rgx_arena_t *arena;
  rgx_conf_state_t conf = test_conf_init(&arena);
  assert(rgx_conf_parse(&conf, &path) == RGX_CONF_ERROR);
  rgx_arena_destroy(arena);
  puts("test_parse_missing_file: SUCCESS");
}

static void
test_parse_unexpected_closing_brace()
{
  char cpath[] = "/tmp/rgnx-test-XXXXXX";
  test_write_conf_file(cpath, "}");
  rgx_str_t path = test_conf_path(cpath);
  rgx_arena_t *arena;
  rgx_conf_state_t conf = test_conf_init(&arena);
  assert(rgx_conf_parse(&conf, &path) == RGX_CONF_ERROR);
  unlink(cpath);
  rgx_arena_destroy(arena);
  puts("test_parse_unexpected_closing_brace: SUCCESS");
}

static void
test_parse_multiple_closing_braces()
{
  char cpath[] = "/tmp/rgnx-test-XXXXXX";
  test_write_conf_file(cpath, "}}");
  rgx_str_t path = test_conf_path(cpath);
  rgx_arena_t *arena;
  rgx_conf_state_t conf = test_conf_init(&arena);
  assert(rgx_conf_parse(&conf, &path) == RGX_CONF_ERROR);
  unlink(cpath);
  rgx_arena_destroy(arena);
  puts("test_parse_multiple_closing_braces: SUCCESS");
}

int
main(void)
{
  test_parse_empty_file();
  test_parse_missing_file();
  test_parse_unexpected_closing_brace();
  test_parse_multiple_closing_braces();
  puts("main: All config tests passed!");
  return 0;
}

