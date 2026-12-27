#include "dcfm.h"
#include <_string.h>

// Loads the contents of a directory into a DirectoryView struct.
// Args:
//  DirectoryView *view:  Pointer to the DirectoryView to populate.
//  const char *path:     Path of the directory to parse.
// Returns:
//  int: 0 on success, -1 on failure.
int ParseDirectory(DirectoryView *view, const char *path) {
  DIR *dir = opendir(path);
  if (!dir) {
    return -1;
  }

  DirectoryElement *elements = NULL;

  struct dirent *entry;
  while ((entry = readdir(dir)) != NULL) {
    struct stat el_stat = {0};
    const int kDirfd = dirfd(dir);
    int err = fstatat(kDirfd, entry->d_name, &el_stat, 0);
    if (err != 0) {
      // Retry with AT_SYMLINK_NOFOLLOW
      int err = fstatat(kDirfd, entry->d_name, &el_stat, AT_SYMLINK_NOFOLLOW);
      if (err != 0) {
        // uhhhh
      }
    }
    DirectoryElement el = {entry->d_type == DT_DIR ? kDirectory : kFile,
                           strdup(entry->d_name), el_stat};
    arrput(elements, el);
  }
  closedir(dir);

  view->directory_name = path;
  view->selected_index = 0;
  view->elements = elements;

  return 0;
}

// Frees the memory allocated for a DirectoryView struct.
// Args:
//  DirectoryView *view:  Pointer to the DirectoryView to free.
void FreeDirectory(DirectoryView *view) {
  for (int i = 0; i < arrlen(view->elements); i++) {
    free(view->elements[i].element_name);
  }
  arrfree(view->elements);
}

// ===== ===== ===== ===== =====

// Poll for events and process them, updating AppState accordingly.
// Args:
//  AppState *state:  Pointer to the AppState to update.
void HandleEvents(AppState *state) {
  struct tb_event event;
  tb_poll_event(&event);

  if (event.type == TB_EVENT_KEY) {
    switch (event.ch) {
    case 'q':
      tb_shutdown();
      FreeDirectory(&state->current_directory);
      exit(0);
    case 'k':
      state->current_directory.selected_index =
          MAX(0, state->current_directory.selected_index - 1);
      break;
    case 'j':
      state->current_directory.selected_index =
          MIN(arrlen(state->current_directory.elements) - 1,
              state->current_directory.selected_index + 1);
      break;
    case 'G':
      state->current_directory.selected_index =
          arrlen(state->current_directory.elements) - 1;
      break;
    }
    switch (event.key) {
    case TB_KEY_CTRL_D:
      state->current_directory.selected_index =
          MIN(state->current_directory.selected_index + 10,
              arrlen(state->current_directory.elements) - 1);
      break;
    case TB_KEY_CTRL_U:
      state->current_directory.selected_index =
          MAX(state->current_directory.selected_index - 10, 0);
      break;
    }
  }
}

// ===== ===== ===== ===== =====

// Prints a string, ending it with "…" if it doesn't fit.
// Args:
//  int x, y:             Position of the first character.
//  int max_x:            Column to stop before (exclusive).
//  uintattr_t fg, bg:    Text and background colours.
//  const char *str:      The string to print.
// Returns:
//  int: The number of columns drawn.
int PrintTruncated(int x, int y, int max_x, uintattr_t fg, uintattr_t bg,
                   const char *str) {
  if (max_x <= x)
    return 0;

  if (widget_str_width(str) <= max_x - x)
    return widget_print_str(x, y, max_x, fg, bg, str);

  // Leave a column free for the ellipsis
  int width = widget_print_str(x, y, max_x - 1, fg, bg, str);
  tb_set_cell(x + width, y, U'…', fg, bg);
  return width + 1;
}

int CountDigits(int n) {
  int count = 0;
  if (n == 0)
    return 1;
  while (n != 0) {
    n /= 10;
    count++;
  }
  return count;
}

void HumanReadableSize(off_t byte_size, char *buf, size_t buf_len) {
  char units[7] = {'B', 'K', 'M', 'G', 'T', 'P', 'E'};
  int divisions = 0;
  double byte_size_f = (double)byte_size;
  while (byte_size_f >= 1024 && divisions < 6) {
    byte_size_f /= 1024;
    divisions++;
  }
  snprintf(buf, buf_len, "%6.1f %c", byte_size_f, units[divisions]);
}

void WidgetDirectoryPane(struct widget_points *points, DirectoryView *view,
                         Theme *theme) {

  // TODO make this a general helper function
  const int kContentStartX = points->x1 + 1;
  const int kContentEndX = points->x2 - 1; // exclusive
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
    tb_set_cell(kContentStartX, points->y1, U'╢', theme->border,
                theme->background_panel);
    int path_width = PrintTruncated(
        kContentStartX + 1, points->y1, kContentEndX - 1, theme->border,
        theme->background_panel, view->directory_name);
    tb_set_cell(kContentStartX + 1 + path_width, points->y1, U'╟',
                theme->border, theme->background_panel);
  }

  // Figure out a window to the array's lines
  int window_start_idx = MAX(0, MIN(view->selected_index - (kContentHeight / 2),
                                    arrlen(view->elements) - kContentHeight));

  for (int line_i = window_start_idx;
       (line_i < arrlen(view->elements) &&
        line_i < window_start_idx + kContentHeight);
       line_i++) {
    const bool kSelected = line_i == view->selected_index;

    // Draw line counter
    const size_t kIndexStrLength = CountDigits(arrlen(view->elements)) + 1;
    char index_string[kIndexStrLength];
    snprintf(index_string, kIndexStrLength, "%d", line_i);
    widget_print_str(kContentStartX, kContentStartY + line_i - window_start_idx,
                     kContentStartX + kIndexStrLength, theme->text_muted,
                     theme->background_panel, index_string);

    // Right-justified size on disk
    char size_string[9];
    HumanReadableSize(view->elements[line_i].element_stat.st_size, size_string,
                      9);
    widget_print_str(kContentEndX - 8,
                     kContentStartY + line_i - window_start_idx, kContentEndX,
                     theme->text_muted, theme->background_panel, size_string);

    // Draw element name
    PrintTruncated(kContentStartX + kIndexStrLength,
                   kContentStartY + line_i - window_start_idx, kContentEndX - 8,
                   kSelected ? theme->text_on_accent : theme->text,
                   kSelected ? theme->accent : theme->background_panel,
                   view->elements[line_i].element_name);
  }
}

void WidgetReaderPane(struct widget_points *points, DirectoryView *view,
                      Theme *theme) {
  const int kContentStartX = points->x1 + 1;
  const int kContentEndX = points->x2 - 1; // exclusive
  const int kContentStartY = points->y1 + 1;
  const int kContentHeight = points->y2 - points->y1 - 2;

  border_redraw(points, theme->border, theme->background_panel);

  // Fill the background
  for (int y = kContentStartY; y < kContentStartY + kContentHeight; y++) {
    for (int x = kContentStartX; x < kContentEndX; x++) {
      tb_set_cell(x, y, ' ', theme->background_panel, theme->background_panel);
    }
  }

  DirectoryElement *selected_element = &view->elements[view->selected_index];

  // File name over the border, if there's room for at least "╢…╟"
  if (kContentEndX - kContentStartX >= 3) {
    tb_set_cell(kContentStartX, points->y1, U'╢', theme->border,
                theme->background_panel);
    int path_width =
        PrintTruncated(kContentStartX + 1, points->y1, kContentEndX - 1,
                       theme->border, theme->background_panel,
                       view->elements[view->selected_index].element_name);
    tb_set_cell(kContentStartX + 1 + path_width, points->y1, U'╟',
                theme->border, theme->background_panel);
  }

  struct passwd *pwd = getpwuid(selected_element->element_stat.st_uid); // Owner
  struct group *grp = getgrgid(selected_element->element_stat.st_gid);  // Group
  char mode_str[16];
  strmode(selected_element->element_stat.st_mode, mode_str);

  widget_print_str(kContentStartX, kContentStartY, kContentEndX, theme->text,
                   theme->background_panel, mode_str);
  widget_print_str(kContentStartX, kContentStartY + 1, kContentEndX,
                   theme->text, theme->background_panel, pwd->pw_name);
  widget_print_str(kContentStartX, kContentStartY + 2, kContentEndX,
                   theme->text, theme->background_panel, grp->gr_name);
}

void WidgetStatusLine(const char *path, Theme *theme) {
  // Draw status line border
  for (int x = 0; x < tb_width(); x++) {
    tb_set_cell(x, tb_height() - 1, ' ', theme->status_text,
                theme->status_background);
  }

  tb_print(0, tb_height() - 1, theme->status_text, theme->status_background,
           path);
}

void DrawTui(AppState *state) {
  tb_clear();

  WidgetStatusLine(state->current_directory.directory_name, &state->theme);

  struct widget_points kDirectoryPoints = {0, tb_width() / 2, 0,
                                           tb_height() - 1};
  struct widget_points kReaderPoints = {tb_width() / 2, tb_width(), 0,
                                        tb_height() - 1};
  WidgetDirectoryPane(&kDirectoryPoints, &state->current_directory,
                      &state->theme);
  WidgetReaderPane(&kReaderPoints, &state->current_directory, &state->theme);

  tb_present();
}

// ===== ===== ===== ===== =====

int main(int argc, char *argv[]) {
  setlocale(LC_ALL, "");
  int err = tb_init();
  if (err != TB_OK) {
    fprintf(stderr, "cannot start terminal UI: %s\n", tb_strerror(err));
    return 1;
  }
  tb_set_output_mode(TB_OUTPUT_TRUECOLOR);

  Theme theme = kThemeAyuMirage;

  DirectoryView view;
  err = ParseDirectory(&view, argc == 1 ? "/" : argv[1]);
  if (err != 0) {
    tb_shutdown();
    return err;
  }

  AppState state = {view, theme};

  while (1) {
    DrawTui(&state);
    HandleEvents(&state);
  }
}
