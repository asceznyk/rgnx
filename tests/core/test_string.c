#include <rgx_core.h>

static void
test_str_dup()
{
  rgx_arena_t *arena = rgx_arena_create(RGX_ARENA_BLOCK_SIZE);
  assert(arena != NULL);
  rgx_str_t src = {
    .data = (u_char *) "hello",
    .len = 5
  };
  rgx_str_t dst = rgx_str_dup(arena, src);
  assert(dst.data != NULL);
  assert(dst.len == 5);
  assert(memcmp(dst.data, "hello", 5) == 0);
  assert(dst.data != src.data);
  rgx_arena_destroy(arena);
}

static void
test_str_dup_empty()
{
  rgx_arena_t *arena = rgx_arena_create(RGX_ARENA_BLOCK_SIZE);
  assert(arena != NULL);
  rgx_str_t src = {
    .data = (u_char *) "",
    .len = 0
  };
  rgx_str_t dst = rgx_str_dup(arena, src);
  assert(dst.len == 0);
  rgx_arena_destroy(arena);
}

static void
test_atoi()
{
  assert(rgx_atoi((u_char *) "0", 1) == 0);
  assert(rgx_atoi((u_char *) "1", 1) == 1);
  assert(rgx_atoi((u_char *) "123", 3) == 123);
  assert(rgx_atoi((u_char *) "987654321", 9) == 987654321);
  assert(rgx_atoi((u_char *) "00042", 5) == 42);
}

static void
test_atoi_invalid()
{
  assert(rgx_atoi((u_char *) "", 0) == RGX_ERROR);
  assert(rgx_atoi((u_char *) "12a", 3) == RGX_ERROR);
  assert(rgx_atoi((u_char *) "a12", 3) == RGX_ERROR);
  assert(rgx_atoi((u_char *) "12 ", 3) == RGX_ERROR);
  assert(rgx_atoi((u_char *) "-12", 3) == RGX_ERROR);
  assert(rgx_atoi((u_char *) "+12", 3) == RGX_ERROR);
}

static void
test_cpystrn()
{
  u_char dst[16];
  u_char *end;
  end = rgx_cpystrn(dst, (u_char *) "hello", sizeof(dst));
  assert(strcmp((char *) dst, "hello") == 0);
  assert(end == dst + 5);
  assert(*end == '\0');
}

static void
test_cpystrn_truncated()
{
  u_char dst[4];
  u_char *end;
  end = rgx_cpystrn(dst, (u_char *) "hello", sizeof(dst)-1);
  assert(memcmp(dst, "hel", 3) == 0);
  assert(dst[3] == '\0');
  assert(end == dst + 3);
}

static void
test_cpystrn_exact_fit()
{
  u_char dst[6];
  u_char *end;
  end = rgx_cpystrn(dst, (u_char *) "hello", sizeof(dst));
  assert(strcmp((char *) dst, "hello") == 0);
  assert(end == dst + 5);
}

static void
test_cpystrn_zero()
{
  u_char dst[4] = { 'a', 'b', 'c', '\0' };
  u_char *end;
  end = rgx_cpystrn(dst, (u_char *) "hello", 0);
  assert(end == dst);
  assert(dst[0] == 'a');
}

static void
test_cpystrn_empty()
{
  u_char dst[4];
  u_char *end;
  end = rgx_cpystrn(dst, (u_char *) "", sizeof(dst));
  assert(dst[0] == '\0');
  assert(end == dst);
}

static void
test_strcasecmp()
{
  assert(rgx_strcasecmp((u_char *) "hello", (u_char *) "hello") == 0);
  assert(rgx_strcasecmp((u_char *) "HELLO", (u_char *) "hello") == 0);
  assert(rgx_strcasecmp((u_char *) "hello", (u_char *) "HELLO") == 0);
  assert(rgx_strcasecmp((u_char *) "HeLLo", (u_char *) "hEllO") == 0);
  assert(rgx_strcasecmp((u_char *) "", (u_char *) "") == 0);
  puts("test_strcasecmp_different: SUCCESS");
}

static void
test_strcasecmp_different()
{
  assert(rgx_strcasecmp((u_char *) "abc", (u_char *) "abd") < 0);
  assert(rgx_strcasecmp((u_char *) "abd", (u_char *) "abc") > 0);
  assert(rgx_strcasecmp((u_char *) "abc", (u_char *) "abcd") < 0);
  assert(rgx_strcasecmp((u_char *) "abcd", (u_char *) "abc") > 0);
  assert(rgx_strcasecmp((u_char *) "ABC", (u_char *) "abd") < 0);
  assert(rgx_strcasecmp((u_char *) "123", (u_char *) "124") < 0);
  puts("test_strcasecmp_different: SUCCESS");
}

int
main(void)
{
  test_str_dup();
  test_str_dup_empty();
  test_atoi();
  test_atoi_invalid();
  test_cpystrn();
  test_cpystrn_truncated();
  test_cpystrn_exact_fit();
  test_cpystrn_zero();
  test_cpystrn_empty();
  test_strcasecmp();
  test_strcasecmp_different();
  puts("main: All string tests passed!");
  return 0;
}

