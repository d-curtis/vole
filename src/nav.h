#ifndef VOLE_NAV_H
#define VOLE_NAV_H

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

#endif
