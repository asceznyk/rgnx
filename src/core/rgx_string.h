#ifndef RGX_STRING_H
#define RGX_STRING_H

#include <rgx_core.h>

typedef struct {
  size_t len;
  u_char *data;
} rgx_str_t;

#define rgx_strlen(s) strlen((const char *)s)
#define rgx_strcmp(s1, s2) strcmp((const char *) s1, (const char *) s2)
#define rgx_memcmp(s1, s2, n) memcmp(s1, s2, n)
#define rgx_memzero(buf, n) (void) memset(buf, 0, n)
#define rgx_memset(buf, c, n) (void) memset(buf, c, n)
#define rgx_memcpy(dst, src, n) (void) memcpy(dst, src, n)
#define rgx_cpymem(dst, src, n) (((u_char *)memcpy(dst, src, n)) + (n))
#define rgx_memmove(dst, src, n) (void) memmove(dst, src, n)
#define rgx_null_string { 0, NULL }
#define rgx_string(str) { sizeof(str) - 1, (u_char *) str }

rgx_str_t rgx_str_dup(rgx_arena_t *arena, rgx_str_t src);
rgx_int_t rgx_atoi(u_char *line, size_t n);
u_char *rgx_cpystrn(u_char *dst, u_char *src, size_t n);
rgx_int_t rgx_strcasecmp(u_char *s1, u_char *s2);

static u_char *
rgx_find_last(u_char *s, size_t n, char c)
{
  while (n--) {
    if (s[n] == c) return s + n;
  }
  return NULL;
}

#endif
