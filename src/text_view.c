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
}

// ------------------------------------------------------------------------------------------------

TextParseResult TextViewFromFile(TextView* view, DirectoryElement* element) {
  FreeTextView(view);
  if (!S_ISREG(element->element_stat.st_mode)) {
    errno = EINVAL;
    return kTextParsedErr;
  }
  FILE* file = fopen(element->full_path, "r");
  if (file == NULL) {
    // errno set by fopen
    return kTextParsedErr;
  }

  // Allocate & read up to TEXTVIEW_MAX_SIZE into a string
  char* buf = malloc(TEXTVIEW_MAX_SIZE + 1);
  size_t n = fread(buf, 1, TEXTVIEW_MAX_SIZE + 1, file);
  fclose(file);
  buf[n] = '\0';

  // Load it into the TextView
  TextViewFromString(view, buf, element->element_name);
  return kTextParsedOK;
}

// ------------------------------------------------------------------------------------------------
