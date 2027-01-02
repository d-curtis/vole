#include "directory.h"
#include "vole.h"

// ------------------------------------------------------------------------------------------------

void FreeTextView(TextView* view) {
  arrfree(view->lines);
  free(view->text);
  free(view->title);
  free(view->last_full_path);
  arrfree(view->nav.search_matches);
  *view = (TextView){0};
}

// ------------------------------------------------------------------------------------------------

void TextViewFromString(TextView* view, char* str, char* title) {
  char* title_dup = strdup(title);
  char** lines = NULL;

  view->text = str;  // Store the address of the start before...

  // Walk through characters in `str`. When we encounter a \n, replace it (stripping any \r too)
  // to terminate the string there & append to `lines`. Then, move up the `str` pointer to
  // after the NULL for the next line, rinse and repeat until the real end of the string.
  for (char* ch = str; *ch; ch++) {
    if (*ch == '\n') {
      if (ch > str && ch[-1] == '\r') {
        ch[-1] = '\0';
      }
      *ch = '\0';
      arrput(lines, str);
      str = ch + 1;
    }
  }
  if (*str) {
    arrput(lines, str);
  }

  BufNav nav =
      {.cursor_row = 0, .cursor_col = 0, .row_count = arrlen(lines), .search_matches = NULL};

  view->title = title_dup;
  view->lines = lines;
  view->nav = nav;
  view->err = 0;
}

// ------------------------------------------------------------------------------------------------

// Caller must free the result. NULL on failure.
static char* ReadFileBytes(const char* path, size_t limit, size_t* out_len) {
  FILE* file = fopen(path, "r");
  if (file == NULL) {
    // errno set by fopen
    return NULL;
  }
  // Allocate & read up to TEXTVIEW_MAX_SIZE
  char* buf = malloc(limit + 1);
  *out_len = fread(buf, 1, limit, file);
  fclose(file);
  return buf;
}

// ------------------------------------------------------------------------------------------------

static void EnsureBytesWontBreakEverything(char* buf, size_t len) {
  size_t i = 0;
  while (i < len) {
    char* ch = &buf[i];
    // Show zero bytes as '.', or they'd end the string early
    if (*ch == '\0') {
      *ch = '.';
      i++;
      continue;
    }

    // Handle multi-byte characters
    int ch_length = tb_utf8_char_length(*ch);
    bool ok = true;
    if (i + ch_length > len) {
      // would be beheaded by our buffer size
      ok = false;
    }
    for (int cont = 1; cont < ch_length; cont++) {
      if (ok && (ch[cont] & 0xC0) != 0x80) {
        // Following byte doesn't have the continuation flags
        ok = false;
      }
    }

    if (ok) {
      i = i + ch_length;
      continue;
    }

    // Bad char, just bin it
    *ch = '?';
    i++;
  }

  // Add our own terminator at the end
  buf[len] = '\0';
}

// ------------------------------------------------------------------------------------------------

FileReadResult TextViewFromFile(TextView* view, DirectoryElement* element) {
  FreeTextView(view);
  view->last_full_path = strdup(element->full_path);
  if (!S_ISREG(element->element_stat.st_mode)) {
    view->err = S_ISDIR(element->element_stat.st_mode) ? EISDIR : EINVAL;
    return kFileReadErr;
  }

  size_t file_len;
  char* file_content = ReadFileBytes(element->full_path, TEXTVIEW_MAX_SIZE, &file_len);
  if (file_content == NULL) {
    view->err = errno;  // Set by fopen
    return kFileReadErr;
  }

  EnsureBytesWontBreakEverything(file_content, file_len);

  TextViewFromString(view, file_content, element->element_name);
  return kFileReadOK;
}

// ------------------------------------------------------------------------------------------------
