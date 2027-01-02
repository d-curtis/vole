#include "vole.h"

// ------------------------------------------------------------------------------------------------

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
  const int kSpace = max_x - x - 1;  // Columns left after ellipsis
  const int kSkip = (int)strlen(str) - kSpace;
  if (side == kTruncateRight) {
    width = widget_print_str(x, y, max_x - 1, fg, bg, str);
    tb_set_cell(x + width, y, U'…', fg, bg);
  } else {
    width = widget_print_str(x + 1, y, max_x, fg, bg, str + MAX(0, kSkip));
    tb_set_cell(x, y, U'…', fg, bg);
  }
  return width + 1;
}

// ------------------------------------------------------------------------------------------------

int CountDigits(int n) {
  int count = 0;
  if (n == 0) return 1;
  while (n != 0) {
    n /= 10;
    count++;
  }
  return count;
}

// ------------------------------------------------------------------------------------------------

int SortTypeToString(char* buf, SortType sort_type, SortFlags sort_flags) {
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

// ------------------------------------------------------------------------------------------------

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

// ------------------------------------------------------------------------------------------------

/// Adjust the overall brightness of a given screen colour
///
/// @param src      Input RGB 8/8/8 colour value
/// @param percent  Percentage of output lightness
/// @return Output RGB 8/8/8 colour value
static uint32_t Darken(uint32_t src, int percent) {
  uint32_t r = (src >> 16) & 0xff;
  uint32_t g = (src >> 8) & 0xff;
  uint32_t b = src & 0xff;
  r = r * percent / 100;
  g = g * percent / 100;
  b = b * percent / 100;
  return (r << 16) | (g << 8) | b;
}

// ------------------------------------------------------------------------------------------------

void SetBrightness(struct widget_points* area, int percent) {
  struct tb_cell* working_cell;
  for (int y = area->y1; y < area->y2; y++) {
    for (int x = area->x1; x < area->x2; x++) {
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

// ------------------------------------------------------------------------------------------------

void DrawBorderText(const char* text, int start_x, int end_x, int y, Theme* theme) {
  if (end_x - start_x >= 3) {
    tb_set_cell(start_x, y, U'╢', theme->border, theme->background_panel);
    int path_width = PrintTruncated(
        start_x + 1,
        y,
        end_x - 1,
        theme->border,
        theme->background_panel,
        text,
        kTruncateLeft
    );
    tb_set_cell(start_x + 1 + path_width, y, U'╟', theme->border, theme->background_panel);
  }
}

// ------------------------------------------------------------------------------------------------

void DrawDirectoryElementRow(
    DirectoryView* view,
    int element_idx,
    int start_x,
    int end_x,
    int y,
    Theme* theme
) {
  const DirectoryElement* kElement = &view->elements[element_idx];

  // Is this element the current cursor position?
  const bool kSelected = element_idx == view->nav.cursor_row;

  // Is this element a match for the currently active search?
  bool is_match = false;
  for (int match_i = 0; match_i < arrlen(view->nav.search_matches); match_i++) {
    if (element_idx == view->nav.search_matches[match_i].row) {
      is_match = true;
      break;
    }
  }

  // Figure out the colours to use
  uint32_t elem_fg, lineno_fg, elem_bg;
  switch ((kSelected << 1) | is_match) {
    case 0b11:  // selected, match
      elem_fg = theme->text_on_accent;
      lineno_fg = theme->accent;
      elem_bg = theme->match_background_current;
      break;
    case 0b10:  // selected, !match
      elem_fg = theme->text_on_accent;
      lineno_fg = theme->accent;
      elem_bg = theme->accent;
      break;
    case 0b01:  // !selected, match
      elem_fg = theme->match_text;
      lineno_fg = theme->match_background;
      elem_bg = theme->match_background;
      break;
    default:  // !selected, !match
      elem_fg = theme->text;
      lineno_fg = theme->text_muted;
      elem_bg = theme->background_panel;
      break;
  }

  // Draw line counter
  const size_t kIndexStrLength = CountDigits(arrlen(view->elements)) + 1;
  char num_str[kIndexStrLength];
  snprintf(num_str, kIndexStrLength, "%d", element_idx + 1);
  widget_print_str(start_x, y, end_x, lineno_fg, theme->background_panel, num_str);

  // Draw size on disk
  char size_str[9];
  HumanReadableSize(kElement->element_stat.st_size, size_str, 9);
  widget_print_str(end_x - 8, y, end_x, theme->text_muted, theme->background_panel, size_str);

  // Draw element icon
  FileIcon icon = LookupFileIcon(kElement->element_name, kElement->element_type);
  tb_set_cell(
      start_x + kIndexStrLength,
      y,
      icon.glyph,
      theme->icon_colors[icon.color],
      theme->background_panel
  );

  // Draw element name
  PrintTruncated(
      start_x + kIndexStrLength + 3,
      y,
      end_x - 8,
      elem_fg,
      elem_bg,
      kElement->element_name,
      kTruncateRight
  );
}
