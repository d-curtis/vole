#include "directory.h"
#include "vole.h"

// ------------------------------------------------------------------------------------------------

void FreeTextView(TextView* view) {
  arrfree(view->lines);
  free(view->text);
  free(view->title);
  arrfree(view->nav.search_matches);
  *view = (TextView){0};
}
// ------------------------------------------------------------------------------------------------

void TextViewFromString(TextView* view, char* str, char* title) {
  char* title_dup = strdup(title);
  char** lines = NULL;

  view->text = str;  // Store the address of the start before...

  // Walk through characters in `str`. When we encounter a \n, replace it to
  // terminate the string there & append to `lines`.
  // Then, move up the `str` pointer to after the NULL for the next line, rinse and repeat
  // until the real end of the string.
  for (char* ch = str; *ch; ch++) {
    if (*ch == '\n') {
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

TextParseResult TextViewFromFile(TextView* view, DirectoryElement* element) {
  FreeTextView(view);
  if (!S_ISREG(element->element_stat.st_mode)) {
    view->err = S_ISDIR(element->element_stat.st_mode) ? EISDIR : EINVAL;
    return kTextParsedErr;
  }

  size_t file_len;
  char* file_content = ReadFileBytes(element->full_path, TEXTVIEW_MAX_SIZE, &file_len);
  if (file_content == NULL) {
    view->err = errno;  // Set by fopen
    return kTextParsedErr;
  }

  // Replace any '\0' in the file with '.' to show binary file file_content
  // TODO: (interpreted as utf-8... for now... hexdump formatter?)
  for (size_t i = 0; i < file_len; i++) {
    if (file_content[i] == '\0') {
      file_content[i] = '.';
    }
  }

  // Add our own terminator at the end
  file_content[file_len] = '\0';

  // Load it into the TextView
  TextViewFromString(view, file_content, element->element_name);

  return kTextParsedOK;
}

// ------------------------------------------------------------------------------------------------
