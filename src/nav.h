#ifndef VOLE_NAV_H
#define VOLE_NAV_H

#include <stdbool.h>

#include "command.h"

// ------------------------------------------------------------------------------------------------

typedef struct {
  int row;
  int col_start;
  int col_end;
} SearchMatch;

typedef struct {
  int cursor_row;
  int cursor_col;
  int row_count;
  SearchMatch* search_matches;
} BufNav;

// ------------------------------------------------------------------------------------------------

/// Attempt to interpret a command as a vim-style navigation, applying it to the BufNav if possible.
///
/// @param[in, out] nav     The BufNav to update.
/// @param command          The vim command to attempt (2j, 12G, ex.)
/// @returns                True if it was a valid navigation, else False
bool ApplyNavCommand(BufNav* nav, const VimCommand* command);

#endif
