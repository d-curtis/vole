#include "dcfm.h"

// Loads the contents of a directory into a DirectoryView struct.
// Args:
//  DirectoryView *view:  Pointer to the DirectoryView to populate.
//  const char *path:     Path of the directory to parse.
// Returns:
//  int: 0 on success, -1 on failure.
int ParseDirectory(DirectoryView *view, const char *path) {
  DIR *dir = opendir(path);
  if (!dir) {
    perror("opendir");
    return -1;
  }

  DirectoryElement *elements = NULL;

  struct dirent *entry;
  while ((entry = readdir(dir)) != NULL) {
    DirectoryElement el = {entry->d_type == DT_DIR ? kDirectory : kFile,
                           strdup(entry->d_name)};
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
    }
  }
}

// ===== ===== ===== ===== =====

void WidgetDirectoryListing(struct widget_points *points, DirectoryView *view,
                            Theme *theme) {
  border_redraw(points, theme->border, theme->background_panel);

  // Directory path over the border
  tb_printf(1, 0, theme->border, theme->background_panel, "╢%s╟",
            view->directory_name);

  for (int i = 0; i < arrlen(view->elements); i++) {
    tb_print(1, i + 1,
             (i == view->selected_index) ? theme->text_on_accent : theme->text,
             (i == view->selected_index) ? theme->accent
                                         : theme->background_panel,
             view->elements[i].element_name);
  }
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

  struct widget_points points = {0, tb_width() / 2, 0, tb_height() - 1};
  WidgetDirectoryListing(&points, &state->current_directory, &state->theme);

  tb_present();
}

// ===== ===== ===== ===== =====

int main(int argc, char *argv[]) {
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
