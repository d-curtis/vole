#ifndef VOLE_SEARCH_H
#define VOLE_SEARCH_H

#include "directory.h"
#include "nav.h"

// ------------------------------------------------------------------------------------------------

/// Compile a regex & check it against each file name in `view->elements`
///
/// Caller owns & must free the result with `arrfree`
///
/// @param view         The view containing elements to match against
/// @param re_str       The regex string to compile
/// @param[out] re_err  Where to put any error from `regcomp` caller may check
/// @param re_flags     Additional flags to pass to `regcomp`
/// @return stb_ds array of SearchMatch structs
SearchMatch* FindElementsByName(DirectoryView* view, const char* re_str, int* re_err, int re_flags);

// ------------------------------------------------------------------------------------------------

/// Find the next match after the current row, wrapping round to the first
///
/// @param search_matches  stb_ds array of matches, in ascending order
/// @param current_row     The row to search from (not included)
/// @return Row of the next match, or -1 if there are no matches
int FindNextIndex(SearchMatch* search_matches, int current_row);

// ------------------------------------------------------------------------------------------------

/// Find the previous match before the current row, wrapping round to the last
///
/// @param search_matches  stb_ds array of matches, in ascending order
/// @param current_row     The row to search from (not included)
/// @return Row of the previous match, or -1 if there are no matches
int FindPrevIndex(SearchMatch* search_matches, int current_row);

#endif
