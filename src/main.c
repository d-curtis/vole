#include "app.h"
#include "vole.h"

// ------------------------------------------------------------------------------------------------

void UpdateFilePreview(AppState* state) {
  // Skip if path was set, but nothing changed
  if (state->file_preview.last_full_path != NULL &&
      strcmp(
          state->file_preview.last_full_path,
          state->current_directory.elements[state->current_directory.nav.cursor_row].full_path
      ) == 0) {
    return;
  }

  // The model has changed since the last frame, so render it
  FileReadResult result = TextViewFromFile(
      &state->file_preview,
      &state->current_directory.elements[state->current_directory.nav.cursor_row]
  );
  if (result == kFileReadErr) {
    // TODO: Create a dummy TextView with a message & the result from errno?
  }
}

// ===== ===== ===== ===== =====

void DrawTui(AppState* state) {
  tb_clear();

  WidgetStatusLine(
      state->vim_buf,
      state->vim_state,
      state->search_buf,
      state->active_mode,
      state->search_valid,
      &state->theme
  );

  struct widget_points kDirectoryPoints = {0, tb_width() / 2, 0, tb_height() - 1};
  struct widget_points kReaderPoints = {tb_width() / 2, tb_width(), 0, tb_height() - 1};
  WidgetDirectoryPane(
      &kDirectoryPoints,
      &state->current_directory,
      state->pane_focus == kFocusDirectory,
      &state->theme
  );
  WidgetReaderPane(
      &kReaderPoints,
      &state->file_preview,
      state->pane_focus == kFocusPreview,
      &state->theme
  );

  // Dimming
  if (state->pane_focus == kFocusDirectory) {
    SetBrightness(&kReaderPoints, 90);
  } else {
    SetBrightness(&kDirectoryPoints, 90);
  }

  if (state->active_mode == kModeHelp) {
    SetBrightness(&(struct widget_points){0, tb_width(), 0, tb_height()}, 75);
    struct widget_points kHelpPoints = {2, tb_width() - 2, 2, tb_height() - 3};
    WidgetHelpPane(&kHelpPoints, &state->theme);
  }

  tb_present();
}

// ===== ===== ===== ===== =====

int main(int argc, char* argv[]) {
  setlocale(LC_ALL, "");
  int err = tb_init();
  if (err != TB_OK) {
    fprintf(stderr, "cannot start terminal UI: %s\n", tb_strerror(err));
    return 1;
  }
  tb_set_output_mode(TB_OUTPUT_TRUECOLOR);

  Theme theme = kThemeAyuMirage;

  DirectoryView view;
  err = ParseDirectory(&view, argc == 1 ? "." : argv[1]);
  if (err != 0) {
    tb_shutdown();
    return err;
  }

  TextView file_preview = {0};

  char vim_buf[VIM_BUF_LEN] = "";
  VimActionState vim_state = kActionParseNone;
  char search_buf[VIM_BUF_LEN] = "";
  ActiveMode active_mode = kModeNormal;
  bool search_valid = true;

  AppState state = {
      .current_directory = view,
      .file_preview = file_preview,
      .theme = theme,
      .vim_buf = vim_buf,
      .vim_state = vim_state,
      .search_buf = search_buf,
      .search_valid = search_valid,
      .active_mode = active_mode,
      .pane_focus = kFocusDirectory,
  };

  while (1) {
    UpdateFilePreview(&state);
    DrawTui(&state);
    HandleEvents(&state);
  }
}
