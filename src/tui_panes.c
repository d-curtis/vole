#include "vole.h"

// ------------------------------------------------------------------------------------------------

// Draw a Directory pane
// Args:
//  struct widget_points* widget_points:  Bounding rectangle
//  DirectoryView* view:                  The view data to render
//  Theme* theme:                         Colour theme to use
void WidgetDirectoryPane(struct widget_points* points, DirectoryView* view, Theme* theme) {
  // TODO make this a general helper function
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
  // TODO ...to here...

  // Directory path over the border, if there's room for at least "╢…╟"
  if (kContentEndX - kContentStartX >= 3) {
    tb_set_cell(kContentStartX, points->y1, U'╢', theme->border, theme->background_panel);
    int path_width = PrintTruncated(
        kContentStartX + 1,
        points->y1,
        kContentEndX - 1,
        theme->border,
        theme->background_panel,
        view->directory_name,
        kTruncateLeft
    );
    tb_set_cell(
        kContentStartX + 1 + path_width,
        points->y1,
        U'╟',
        theme->border,
        theme->background_panel
    );
  }

  // Sort mode over bottom border
  if (kContentEndX - kContentStartX >= 3) {
    tb_set_cell(kContentStartX, points->y2 - 1, U'╢', theme->border, theme->background_panel);
    char sort_str[16];
    int sort_str_len = SortTypeToString(sort_str, view->sort_type, view->sort_flags);
    tb_print(kContentStartX + 1, points->y2 - 1, theme->border, theme->background_panel, sort_str);
    tb_set_cell(
        kContentStartX + 1 + sort_str_len,
        points->y2 - 1,
        U'╟',
        theme->border,
        theme->background_panel
    );
  }

  // Figure out a window to the array's lines
  int window_start_idx = MAX(
      0,
      MIN(view->selected_index - (kContentHeight / 2), arrlen(view->elements) - kContentHeight)
  );

  for (int line_i = window_start_idx;
       (line_i < arrlen(view->elements) && line_i < window_start_idx + kContentHeight);
       line_i++) {
    const bool kSelected = line_i == view->selected_index;

    // Figure out colours for line numbers & element names
    bool is_match = false;
    for (int match_i = 0; match_i < arrlen(view->search_matches); match_i++) {
      if (line_i == view->search_matches[match_i]) {
        is_match = true;
        break;
      }
    }

    uint32_t elem_fg = (kSelected)  ? theme->text_on_accent
                       : (is_match) ? theme->match_text
                                    : theme->text;
    uint32_t lineno_fg = (kSelected)  ? theme->accent
                         : (is_match) ? theme->match_background
                                      : theme->text_muted;
    uint32_t elem_bg = (kSelected)  ? ((is_match) ? theme->match_background_current : theme->accent)
                       : (is_match) ? theme->match_background
                                    : theme->background_panel;

    // Draw line counter
    const size_t kIndexStrLength = CountDigits(arrlen(view->elements)) + 1;
    char index_string[kIndexStrLength];
    snprintf(index_string, kIndexStrLength, "%d", line_i + 1);
    widget_print_str(
        kContentStartX,
        kContentStartY + line_i - window_start_idx,
        kContentStartX + kIndexStrLength,
        lineno_fg,
        theme->background_panel,
        index_string
    );

    // Right-justified size on disk
    char size_string[9];
    HumanReadableSize(view->elements[line_i].element_stat.st_size, size_string, 9);
    widget_print_str(
        kContentEndX - 8,
        kContentStartY + line_i - window_start_idx,
        kContentEndX,
        theme->text_muted,
        theme->background_panel,
        size_string
    );

    // Draw element icon
    FileIcon icon =
        LookupFileIcon(view->elements[line_i].element_name, view->elements[line_i].element_type);
    tb_set_cell(
        kContentStartX + kIndexStrLength,
        kContentStartY + line_i - window_start_idx,
        icon.glyph,
        theme->icon_colors[icon.color],
        theme->background_panel
    );

    // Draw element name

    PrintTruncated(
        kContentStartX + kIndexStrLength + 3,
        kContentStartY + line_i - window_start_idx,
        kContentEndX - 8,
        elem_fg,
        elem_bg,
        view->elements[line_i].element_name,
        kTruncateRight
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
