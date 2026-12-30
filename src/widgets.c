#include "vole.h"

// Prints a string, ending it with "…" if it doesn't fit.
// Args:
//  int x, y:             Position of the first character.
//  int max_x:            Column to stop before (exclusive).
//  uintattr_t fg, bg:    Text and background colours.
//  const char *str:      The string to print.
// Returns:
//  int: The number of columns drawn.
int PrintTruncated(
    int x,
    int y,
    int max_x,
    uintattr_t fg,
    uintattr_t bg,
    const char* str,
    TruncateSide side
) {
  if (max_x <= x) return 0;

  // No need
  if (widget_str_width(str) <= max_x - x) return widget_print_str(x, y, max_x, fg, bg, str);

  // Leave a column free for the ellipsis
  int width;
  if (side == kTruncateRight) {
    width = widget_print_str(x, y, max_x - 1, fg, bg, str);
    tb_set_cell(x + width, y, U'…', fg, bg);
  } else {
    width = widget_print_str(x + 1, y, max_x, fg, bg, str + MAX(0, strlen(str) - max_x + 3));
    tb_set_cell(x, y, U'…', fg, bg);
  }
  return width + 1;
}

int CountDigits(int n) {
  int count = 0;
  if (n == 0) return 1;
  while (n != 0) {
    n /= 10;
    count++;
  }
  return count;
}

int SortModeToString(char* buf, SortType sort_type, SortFlags sort_flags) {
  char mode_str[5] = "";
  switch (sort_type) {
    case kSortName:
      strncpy(mode_str, "A..Z", 4);
      break;
    case kSortExtension:
      strncpy(mode_str, ".a.z", 4);
      break;
    case kSortModified:
      strncpy(mode_str, "Time", 4);
      break;
    case kSortSize:
      strncpy(mode_str, "Size", 4);
      break;
  }

  snprintf(
      buf,
      14,
      "%s (%s%s)",
      mode_str,
      sort_flags & kSortFlagReverse ? "↑" : " ",
      sort_flags & kSortFlagDirectoriesFirst ? "≡" : " "
  );

  return 9;
}

void HumanReadableSize(off_t byte_size, char* buf, size_t buf_len) {
  char units[7] = {'B', 'K', 'M', 'G', 'T', 'P', 'E'};
  int divisions = 0;
  double byte_size_f = (double)byte_size;
  while (byte_size_f >= 1024 && divisions < 6) {
    byte_size_f /= 1024;
    divisions++;
  }
  snprintf(buf, buf_len, "%6.1f %c", byte_size_f, units[divisions]);
}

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
    int sort_str_len = SortModeToString(sort_str, view->sort_type, view->sort_flags);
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

static uint32_t Darken(uint32_t src, int percent) {
  uint32_t r = (src >> 16) & 0xff;
  uint32_t g = (src >> 8) & 0xff;
  uint32_t b = src & 0xff;
  r = r * percent / 100;
  g = g * percent / 100;
  b = b * percent / 100;
  return (r << 16) | (g << 8) | b;
}

void ScreenBrightness(int percent) {
  struct tb_cell* working_cell;
  for (int y = 0; y < tb_height(); y++) {
    for (int x = 0; x < tb_width(); x++) {
      tb_get_cell(x, y, 1, &working_cell);
      tb_set_cell(
          x,
          y,
          working_cell->ch,
          Darken(working_cell->fg, percent),
          Darken(working_cell->bg, percent)
      );
    }
  }
}
