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
