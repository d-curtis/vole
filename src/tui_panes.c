#include "vole.h"

// ------------------------------------------------------------------------------------------------

// Draw a Directory pane; This is a pane displaying a given DirectoryView as a navigable list
// Args:
//  struct widget_points* widget_points:  Bounding rectangle
//  DirectoryView* view:                  The view data to render
//  Theme* theme:                         Colour theme to use
void WidgetDirectoryPane(struct widget_points* points, DirectoryView* view, Theme* theme) {
  const int kContentStartX = points->x1 + 1;
  const int kContentEndX = points->x2 - 1;  // exclusive
  const int kContentStartY = points->y1 + 1;
  const int kContentHeight = points->y2 - points->y1 - 2;

  border_redraw(points, theme->border, theme->background_panel);

  // Fill the background
  for (int y = kContentStartY; y < kContentStartY + kContentHeight; y++) {
    for (int x = kContentStartX; x < kContentEndX; x++) {
      tb_set_cell(x, y, ' ', theme->background_panel, theme->background_panel);
    }
  }

  // Directory path over the border, if there's room for at least "╢…╟"
  DrawBorderText(view->directory_name, kContentStartX, kContentEndX, points->y1, theme);

  // Sort mode over bottom border
  char sort_str[16];
  int sort_str_len = SortTypeToString(sort_str, view->sort_type, view->sort_flags);
  DrawBorderText(
      sort_str,
      kContentStartX,
      kContentStartX + sort_str_len,
      kContentStartY + kContentHeight,
      theme
  );

  // Figure out an array offset for windowed vertical scrolling
  int window_offset = MAX(
      0,
      MIN(view->selected_index - (kContentHeight / 2), arrlen(view->elements) - kContentHeight)
  );

  // Draw the element rows, from the scroll offset
  for (int elem_idx = window_offset;
       (elem_idx < arrlen(view->elements) && elem_idx < window_offset + kContentHeight);
       elem_idx++) {
    DrawDirectoryElementRow(
        view,
        elem_idx,
        kContentStartX,
        kContentEndX,
        kContentStartY + elem_idx - window_offset,
        theme
    );
  }
}

// ------------------------------------------------------------------------------------------------

// Draw a Reader pane
// Args:
//  struct widget_points* widget_points:  Bounding rectangle
//  DirectoryView* view:                  The view data to render
//  Theme* theme:                         Colour theme to use
void WidgetReaderPane(struct widget_points* points, DirectoryView* view, Theme* theme) {
  const int kContentStartX = points->x1 + 1;
  const int kContentEndX = points->x2 - 1;  // exclusive
  const int kContentStartY = points->y1 + 1;
  const int kContentHeight = points->y2 - points->y1 - 2;

  border_redraw(points, theme->border, theme->background_panel);

  // Fill the background
  for (int y = kContentStartY; y < kContentStartY + kContentHeight; y++) {
    for (int x = kContentStartX; x < kContentEndX; x++) {
      tb_set_cell(x, y, ' ', theme->background_panel, theme->background_panel);
    }
  }

  DirectoryElement* selected_element = &view->elements[view->selected_index];

  // File name over the border, if there's room for at least "╢…╟"
  DrawBorderText(selected_element->element_name, kContentStartX, kContentEndX, points->y1, theme);
  /*
  if (kContentEndX - kContentStartX >= 3) {
    tb_set_cell(kContentStartX, points->y1, U'╢', theme->border, theme->background_panel);
    int path_width = PrintTruncated(
        kContentStartX + 1,
        points->y1,
        kContentEndX - 1,
        theme->border,
        theme->background_panel,
        view->elements[view->selected_index].element_name,
        kTruncateRight
    );
    tb_set_cell(
        kContentStartX + 1 + path_width,
        points->y1,
        U'╟',
        theme->border,
        theme->background_panel
    );
  }
  */

  struct passwd* pwd = getpwuid(selected_element->element_stat.st_uid);  // Owner
  struct group* grp = getgrgid(selected_element->element_stat.st_gid);   // Group
  char mode_str[16];
  strmode(selected_element->element_stat.st_mode, mode_str);

  widget_print_str(
      kContentStartX,
      kContentStartY,
      kContentEndX,
      theme->text,
      theme->background_panel,
      mode_str
  );
  widget_print_str(
      kContentStartX,
      kContentStartY + 1,
      kContentEndX,
      theme->text,
      theme->background_panel,
      pwd->pw_name
  );
  widget_print_str(
      kContentStartX,
      kContentStartY + 2,
      kContentEndX,
      theme->text,
      theme->background_panel,
      grp->gr_name
  );
}

// ------------------------------------------------------------------------------------------------

// Draw a Help reader pane
// Args:
//  struct widget_points* widget_points:  Bounding rectangle
//  Theme* theme:                         Colour theme to use
void WidgetHelpPane(struct widget_points* points, Theme* theme) {
  const int kContentStartX = points->x1 + 1;
  const int kContentEndX = points->x2 - 1;  // exclusive
  const int kContentStartY = points->y1 + 1;
  const int kContentHeight = points->y2 - points->y1 - 2;

  border_redraw(points, theme->border, theme->background_popup);

  // Fill the background
  for (int y = kContentStartY; y < kContentStartY + kContentHeight; y++) {
    for (int x = kContentStartX; x < kContentEndX; x++) {
      tb_set_cell(x, y, ' ', theme->background_popup, theme->background_popup);
    }
  }

  // Title over border, if there's room for at least "╢…╟"
  if (kContentEndX - kContentStartX >= 3) {
    tb_set_cell(kContentStartX, points->y1, U'╢', theme->border, theme->background_popup);
    int path_width = PrintTruncated(
        kContentStartX + 1,
        points->y1,
        kContentEndX - 1,
        theme->border,
        theme->background_popup,
        "Help",
        kTruncateRight
    );
    tb_set_cell(
        kContentStartX + 1 + path_width,
        points->y1,
        U'╟',
        theme->border,
        theme->background_popup
    );
  }

  // "? or <ESC> to close"
  if (kContentEndX - kContentStartX >= 3) {
    tb_set_cell(kContentEndX - 21, points->y2 - 1, U'╢', theme->border, theme->background_popup);
    int path_width = PrintTruncated(
        kContentEndX - 20,
        points->y2 - 1,
        kContentEndX - 1,
        theme->border,
        theme->background_popup,
        "? or <ESC> to close",
        kTruncateRight
    );
    tb_set_cell(
        kContentEndX - 20 + path_width,
        points->y2 - 1,
        U'╟',
        theme->border,
        theme->background_popup
    );
  }

  tb_print(
      kContentStartX,
      kContentStartY + 1,
      theme->text,
      theme->background_popup,
      "?: You are here!"
  );
}

// ------------------------------------------------------------------------------------------------

// Draw the status line
// Args:
//  const char* vim_buf:      The current action buffer
//  VimActionState vim_state: Parse state for the current action buffer
//  const char* search_buf:   The current search buffer
//  ActiveMode mode:          The current UI mode
//  bool search_valid:        Whether the search buffer is valid
//  Theme* theme:             Colour theme to use
void WidgetStatusLine(
    const char* vim_buf,
    VimActionState vim_state,
    const char* search_buf,
    ActiveMode mode,
    bool search_valid,
    Theme* theme
) {
  // Draw status line background
  for (int x = 0; x < tb_width(); x++) {
    tb_set_cell(x, tb_height() - 1, ' ', theme->status_text, theme->status_background);
  }

  switch (mode) {
    case kModeNormal:
      tb_set_cell(0, tb_height() - 1, '>', theme->status_text, theme->status_background);
      tb_print(1, tb_height() - 1, theme->status_text, theme->status_background, vim_buf);
      break;
    case kModeSearching:
      tb_set_cell(0, tb_height() - 1, '/', theme->status_text, theme->status_background);
      tb_print(
          1,
          tb_height() - 1,
          (search_valid) ? theme->status_text : theme->error,
          theme->status_background,
          search_buf
      );
      break;
    case kModeHelp:
      // Dunno what we want here yet?
      break;
  }
}
