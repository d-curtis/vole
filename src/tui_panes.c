#include "vole.h"

// ------------------------------------------------------------------------------------------------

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
  SortTypeToString(sort_str, view->sort_type, view->sort_flags);
  DrawBorderText(sort_str, kContentStartX, kContentEndX, kContentStartY + kContentHeight, theme);

  // Figure out an array offset for windowed vertical scrolling
  int window_offset = MAX(
      0,
      MIN(view->nav.cursor_row - (kContentHeight / 2), arrlen(view->elements) - kContentHeight)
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

void WidgetReaderPane(struct widget_points* points, TextView* view, Theme* theme) {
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

  if (view->title == NULL) {
    char err_title[32];
    snprintf(err_title, 32, "TextView not loaded: [%d]", view->err);
    const char* err_msg = strerror(view->err);

    const int kSpaceX = kContentEndX - kContentStartX;

    widget_print_str(
        kContentStartX + widget_pad_center(widget_str_width(err_title), kSpaceX),
        kContentStartY + kContentHeight / 2 - 1,
        kContentEndX,
        theme->text,
        theme->background_panel,
        err_title
    );
    widget_print_str(
        kContentStartX + widget_pad_center(widget_str_width(err_msg), kSpaceX),
        kContentStartY + kContentHeight / 2,
        kContentEndX,
        theme->error,
        theme->background_panel,
        err_msg
    );

    return;
  }

  // File name over the border
  DrawBorderText(view->title, kContentStartX, kContentEndX, points->y1, theme);

  // Quick proof of concept, just print the first few lines without a nav
  for (int i = 0; i < kContentHeight && i < arrlen(view->lines); i++) {
    widget_print_str(
        kContentStartX,
        kContentStartY + i,
        kContentEndX,
        theme->text,
        theme->background_panel,
        view->lines[i]
    );
  }
}

// ------------------------------------------------------------------------------------------------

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

  // Select colour for the vim prompt
  uint32_t prompt_fg;
  switch (vim_state) {
    case kActionParsePending:
      prompt_fg = theme->accent;
      break;
    default:
      prompt_fg = theme->text_muted;
  }

  switch (mode) {
    case kModeNormal:
      tb_set_cell(0, tb_height() - 1, '>', prompt_fg, theme->status_background);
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
