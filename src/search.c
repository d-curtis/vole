#include "vole.h"

// Compile a regex & check it against each file name in `view->elements`
// Caller owns & must free the result with `arrfree`
// Args:
//  DirectoryView *view:  The view containing elements to match against
//  const char *re_str:   The regex string to compile
//  int *re_err:          Where to put any error from `regcomp` caller may check
//  int re_flags:         Additional flags to pass to `regcomp`
// Returns:
//  Pointer to a stb_ds array containing indexes of any matching elements
//
int *FindElementsByName(DirectoryView *view, const char *re_str, int *re_err,
                        int re_flags) {
  regex_t re;
  int *matched_elements = NULL;

  *re_err = regcomp(&re, re_str, REG_EXTENDED | REG_NOSUB | re_flags);
  if (*re_err != 0) {
    return matched_elements;
  }

  for (int i = 0; i < arrlen(view->elements); i++) {
    if (regexec(&re, view->elements[i].element_name, 0, NULL, 0) == 0) {
      arrput(matched_elements, i);
    }
  }
  regfree(&re);

  return matched_elements;
}

// Find the next match after the current row, wrapping round to the first
// Args:
//  int *search_matches:  stb_ds array of matching indexes, in ascending order
//  int current_index:    The row to search from (not included)
// Returns:
//  Index of the next matching element, or -1 if there are no matches
//
int FindNextIndex(int *search_matches, int current_index) {
  if (arrlen(search_matches) == 0) {
    return -1;
  }

  for (int i = 0; i < arrlen(search_matches); i++) {
    if (search_matches[i] > current_index) {
      return search_matches[i];
    }
  }

  return search_matches[0];
}

// Find the previous match before the current row, wrapping round to the last
// Args:
//  int *search_matches:  stb_ds array of matching indexes, in ascending order
//  int current_index:    The row to search from (not included)
// Returns:
//  Index of the next matching element, or -1 if there are no matches
//
int FindPrevIndex(int *search_matches, int current_index) {
  if (arrlen(search_matches) == 0) {
    return -1;
  }

  for (int i = arrlen(search_matches) - 1; i >= 0; i--) {
    if (search_matches[i] < current_index) {
      return search_matches[i];
    }
  }

  return search_matches[arrlen(search_matches) - 1];
}
