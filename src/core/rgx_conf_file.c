#include <rgx_core.h>

static rgx_int_t rgx_conf_lex_args(rgx_conf_state_t *conf);
static rgx_int_t rgx_conf_handler(rgx_conf_state_t *conf, rgx_int_t plast);

static rgx_int_t
rgx_conf_lex_args(rgx_conf_state_t *conf)
{
  u_char *start, ch, *src, *dst;
  off_t file_size;
  rgx_uint_t found, expected_space, prev_was_space, sharp_comment, variable;
  rgx_uint_t quoted, s_quoted, d_quoted, start_line;
  rgx_buf_t *buf;
  rgx_str_t *word;
  size_t len;
  ssize_t n, size;
  found = 0;
  expected_space = 0;
  prev_was_space = 1;
  sharp_comment = 0;
  variable = 0;
  quoted = 0;
  s_quoted = 0;
  d_quoted = 0;
  conf->args->nelts = 0;
  buf = conf->conf_file->buffer;
  start = buf->pos;
  start_line = conf->conf_file->line;
  file_size = rgx_file_size(&conf->conf_file->file.info);
  for (;;) {
    if (buf->pos >= buf->last) {
      if (conf->conf_file->file.offset >= file_size) {
        if (conf->args->nelts > 0 || !prev_was_space) {
          if (conf->conf_file->file.fd == RGX_INVALID_FILE) {
            rgx_conf_log_error(
              "unexpected end of argument! missing \";\""
            );
            return RGX_ERROR;
          }
          rgx_conf_log_error(
            "unexpected EOF! \";\" or \"}\" is missing"
          );
          return RGX_ERROR;
        }
        return RGX_CONF_FILE_DONE;
      }
      len = buf->pos - start;
      if (len == RGX_CONF_BUFFER) {
        conf->conf_file->line = start_line;
        rgx_conf_log_error(
          "argument too long \"%.*s...\"",
          10, start
        );
        return RGX_ERROR;
      }
      if (len)
        rgx_memmove(buf->start, start, len);
      size = (ssize_t) (file_size - conf->conf_file->file.offset);
      if (size > buf->end - (buf->start + len))
        size = buf->end - (buf->start + len);
      n = rgx_read_file(
        &conf->conf_file->file, buf->start + len,
        size, conf->conf_file->file.offset
      );
      if (n != size) {
        rgx_log_error(
          "rgx_conf_lex_args: \"n != size\" after rgx_read_file"
        );
        return RGX_ERROR;
      }
      buf->pos = buf->start + len;
      buf->last = buf->pos + n;
      start = buf->start;
    }
    ch = *buf->pos++;
    if (ch == LF) {
      conf->conf_file->line++;
      if (sharp_comment)
        sharp_comment = 0;
    }
    if (sharp_comment)
      continue;
    if (quoted) {
      quoted = 0;
      continue;
    }
    if (expected_space) {
      if (ch == ' ' || ch == CR || ch == LF || ch == '\t') {
        prev_was_space = 1;
        expected_space = 0;
        continue;
      }
      if (ch == ';')
        return RGX_OK;
      if (ch == '{')
        return RGX_CONF_BLOCK_START;
      if (ch == ')') {
        prev_was_space = 1;
        expected_space = 0;
      } else {
        rgx_conf_log_error("unexpected \"%c\"", ch);
        return RGX_ERROR;
      }
    }
    if (prev_was_space) {
      start = buf->pos - 1;
      start_line = conf->conf_file->line;
      if (ch == ' ' || ch == CR || ch == LF || ch == '\t')
        continue;
      switch (ch) {
        case ';':
        case '{':
          if (conf->args->nelts == 0) {
            rgx_conf_log_error("unexpected \"%c\"", ch);
            return RGX_ERROR;
          }
          if (ch == '{')
            return RGX_CONF_BLOCK_START;
          return RGX_OK;
        case '}':
          if (conf->args->nelts != 0) {
            rgx_conf_log_error("unexpected \"%c\"", ch);
            return RGX_ERROR;
          }
          return RGX_CONF_BLOCK_DONE;
        case '#':
          sharp_comment = 1;
          continue;
        case '\\':
          quoted = 1;
          prev_was_space = 0;
          continue;
        case '"':
          start++;
          d_quoted = 1;
          prev_was_space = 0;
          continue;
        case '\'':
          start++;
          s_quoted = 1;
          prev_was_space = 0;
          continue;
        case '$':
          variable = 1;
          prev_was_space = 0;
          continue;
        default:
          prev_was_space = 0;
      }
    } else {
      if (ch == '{' && variable)
        continue;
      variable = 0;
      if (ch == '\\') {
        quoted = 1;
        continue;
      }
      if (ch == '$') {
        variable = 1;
        continue;
      }
      if (d_quoted) {
        if (ch == '"') {
          d_quoted = 0;
          expected_space = 1;
          found = 1;
        }
      } else if (s_quoted) {
        if (ch == '\'') {
          s_quoted = 0;
          expected_space = 1;
          found = 1;
        }
      } else if (
        ch == ' ' || ch == CR || ch == LF ||
        ch == '\t' || ch == ';' || ch == '{'
      ) {
        prev_was_space = 1;
        found = 1;
      }
      if (found) {
        word = rgx_array_push(conf->args);
        if (word == NULL) {
          rgx_log_error(
            "rgx_conf_lex_args: error on rgx_array_push..",
            "word == NULL"
          );
          return RGX_ERROR;
        }
        word->data = rgx_arena_alloc(conf->arena, buf->pos - start);
        if (word->data == NULL) {
          rgx_log_error(
            "rgx_conf_lex_args: error on rgx_arena_alloc..",
            "word->data == NULL"
          );
          return RGX_ERROR;
        }
        for (
          dst = word->data, src = start, len = 0;
          src < buf->pos - 1;
          len++
        ) {
          if (*src == '\\') {
            switch(src[1]) {
              case '\'':
              case '"':
              case '\\':
                src++;
                break;
              case 't':
                src += 2;
                *dst++ = '\t';
                continue;
              case 'r':
                src += 2;
                *dst++ = '\r';
                continue;
              case 'n':
                src += 2;
                *dst++ = '\n';
                continue;
            }
          }
          *dst++ = *src++;
        }
        *dst = '\0';
        word->len = len;
        found = 0;
        if (ch == ';')
          return RGX_OK;
        if (ch == '{')
          return RGX_CONF_BLOCK_START;
      }
    }
  }
}

static rgx_int_t
rgx_conf_handler(rgx_conf_state_t *conf, rgx_int_t plast)
{
  rgx_uint_t i, found;
  void *conf_ctx, **confp_ctx;
  rgx_str_t *name;
  rgx_command_t *cmd;
  char *rv;
  name = conf->args->elts;
  found = 0;
  for (i = 0; conf->cycle->modules[i]; i++) {
    cmd = conf->cycle->modules[i]->commands;
    if (cmd == NULL)
      continue;
    for (; cmd->name.len; cmd++) {
      if (name->len != cmd->name.len)
        continue;
      if (rgx_strcmp(name->data, cmd->name.data) != 0)
        continue;
      found = 1;
      if (
        conf->cycle->modules[i]->type != RGX_CONF_MODULE &&
        conf->cycle->modules[i]->type != conf->module_type
      )
        continue;
      if (!(cmd->type & conf->cmd_type)) /* check directive location */
        continue;
      if (!(cmd->type & RGX_CONF_BLOCK) && plast != RGX_OK) {
        rgx_conf_log_error(
          "directive should end with \";\""
        );
        return RGX_ERROR;
      }
      if ((cmd->type & RGX_CONF_BLOCK) && plast != RGX_CONF_BLOCK_START) {
        rgx_conf_log_error(
          "block directives must start with \"{\""
        );
        return RGX_ERROR;
      }
      if (!(cmd->type & RGX_CONF_ANY)) {
        if (cmd->type & RGX_CONF_FLAG) {
          if (conf->args->nelts != 2)
            goto invalid;
        }
        if (cmd->type & RGX_CONF_1MORE) {
          if (conf->args->nelts < 2)
            goto invalid;
        }
        if (cmd->type & RGX_CONF_2MORE) {
          if (conf->args->nelts < 3)
            goto invalid;
        }
        if (conf->args->nelts > RGX_CONF_MAX_ARGS)
          goto invalid;
      }
      conf_ctx = NULL;
      if (cmd->type & RGX_CONF_DIRECT || cmd->type & RGX_CONF_BLOCK) {
        conf_ctx = ((void **)conf->ctx)[conf->cycle->modules[i]->index];
      } /*else if (cmd->type & RGX_CONF_MAIN) {
        conf_ctx = &(((void **)conf->ctx)[conf->cycle->modules[i]->index]);
      }*/
      rv = cmd->set(conf, cmd, conf_ctx);
      if (rv == RGX_CONF_OK)
        return RGX_OK;
      rgx_conf_log_error(
        "error in config parsing: directive \"%s\"",
        name->data
      );
      return RGX_ERROR;
    }
  }
  if (found) {
    rgx_conf_log_error(
      "directive \"%s\" is not allowed here!",
      name->data
    );
    return RGX_ERROR;
  }
  rgx_conf_log_error(
    "unknown directive: \"%.*s\"",
    (int)name->len,
    name->data
  );
  return RGX_ERROR;
invalid:
  rgx_conf_log_error(
    "invalid number of arguments in \"%s\" directive",
    name->data
  );
  return RGX_ERROR;
}

char *
rgx_conf_parse(rgx_conf_state_t *conf, rgx_str_t *filename)
{
  rgx_fd_t fd;
  rgx_int_t rc;
  rgx_buf_t buf;
  rgx_conf_file_t *prev, conf_file;
  enum {
    parse_file = 0,
    parse_block,
    parse_param
  } type;
  if (filename) {
    fd = rgx_open_file(filename->data, RGX_FILE_RDONLY, RGX_FILE_OPEN, 0);
    if (fd == RGX_INVALID_FILE) {
      rgx_conf_log_error("INVALID file");
      return RGX_CONF_ERROR;
    }
    prev = conf->conf_file;
    conf->conf_file = &conf_file;
    if (rgx_fd_info(fd, &conf->conf_file->file.info) == RGX_FILE_ERROR) {
      rgx_log_error(
        "rgx_conf_parse: rgx_fd_info on \"%s\" failed",
        filename->data
      );
    }
    conf->conf_file->buffer = &buf;
    buf.start = rgx_malloc(RGX_CONF_BUFFER);
    buf.pos = buf.start;
    buf.last = buf.start;
    buf.end = buf.start + RGX_CONF_BUFFER;
    buf.temporary = 1;
    conf->conf_file->line = 1;
    conf->conf_file->file.fd = fd;
    conf->conf_file->file.name.len = filename->len;
    conf->conf_file->file.name.data = filename->data;
    conf->conf_file->file.offset = 0;
    type = parse_file;
  } else if (conf->conf_file->file.fd != RGX_INVALID_FILE) {
    type = parse_block;
  } else {
    type = parse_param;
  }
  for (;;) {
    rc = rgx_conf_lex_args(conf);
    rgx_log_debug("rgx_conf_parse: rc = %d, type = %d", rc, type);
    if (rc == RGX_ERROR)
      goto done;
    if (rc == RGX_CONF_BLOCK_START) {
      if (type == parse_param) {
        rgx_conf_log_error("block directives are not allowed!");
        goto failed;
      }
    }
    if (rc == RGX_CONF_BLOCK_DONE) {
      if (type != parse_block) {
        rgx_conf_log_error("unexpected \"}\"");
        goto failed;
      }
      goto done;
    }
    if (rc == RGX_CONF_FILE_DONE) {
      if (type == parse_block) {
        rgx_conf_log_error("unexpected EOF.. expected \"}\"");
        goto failed;
      }
      goto done;
    }
    rc = rgx_conf_handler(conf, rc);
    if (rc == RGX_ERROR)
      goto failed;
  }
failed:
  rc = RGX_ERROR;
done:
  if (filename) {
    if (conf->conf_file->buffer->start)
      rgx_free(conf->conf_file->buffer->start);
    if (rgx_close_file(fd) == RGX_FILE_ERROR) {
      rgx_log_error("rgx_conf_parse: close file failed!");
      rc = RGX_ERROR;
    }
  }
  if (rc == RGX_ERROR)
    return RGX_CONF_ERROR;
  return RGX_CONF_OK;
}

char *
rgx_conf_set_flag_slot(
  rgx_conf_state_t *conf, rgx_command_t *cmd, void *conf_ctx
)
{
  rgx_flag_t *fp;
  rgx_str_t *values;
  fp = (rgx_flag_t *) (conf_ctx + cmd->offset);
  if (*fp != RGX_CONF_UNSET)
    return "is duplicate";
  values = conf->args->elts;
  if (rgx_strcasecmp(values[1].data, (u_char *) "on") == 0)
    *fp = 1;
  else if (rgx_strcasecmp(values[1].data, (u_char *) "off") == 0)
    *fp = 0;
  else
    return RGX_CONF_ERROR;
  return RGX_CONF_OK;
}

