#include "vole.h"

// ------------------------------------------------------------------------------------------------

SearchMatch*
FindElementsByName(DirectoryView* view, const char* re_str, int* re_err, int re_flags) {
  regex_t re;
  SearchMatch* matched_elements = NULL;

  *re_err = regcomp(&re, re_str, REG_EXTENDED | REG_NOSUB | re_flags);
  if (*re_err != 0) {
    return matched_elements;
  }

  for (int i = 0; i < arrlen(view->elements); i++) {
    if (regexec(&re, view->elements[i].element_name, 0, NULL, 0) == 0) {
      SearchMatch m = {i, 0, 0};
      arrput(matched_elements, m);
    }
  }
  regfree(&re);

  return matched_elements;
}

// ------------------------------------------------------------------------------------------------

int FindNextIndex(SearchMatch* search_matches, int current_row) {
  if (arrlen(search_matches) == 0) {
    return -1;
  }

  for (int i = 0; i < arrlen(search_matches); i++) {
    if (search_matches[i].row > current_row) {
      return search_matches[i].row;
    }
  }

  return search_matches[0].row;
}

// ------------------------------------------------------------------------------------------------

int FindPrevIndex(SearchMatch* search_matches, int current_row) {
  if (arrlen(search_matches) == 0) {
    return -1;
  }

  for (int i = arrlen(search_matches) - 1; i >= 0; i--) {
    if (search_matches[i].row < current_row) {
      return search_matches[i].row;
    }
  }

  return search_matches[arrlen(search_matches) - 1].row;
}
