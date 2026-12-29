#include "vole.h"

// ===== ===== ===== ===== =====

void DrawTui(AppState *state) {
  tb_clear();

  WidgetStatusLine(state->vim_buf, state->vim_state, state->search_buf,
                   state->active_mode, state->search_valid, &state->theme);

  struct widget_points kDirectoryPoints = {0, tb_width() / 2, 0,
                                           tb_height() - 1};
  struct widget_points kReaderPoints = {tb_width() / 2, tb_width(), 0,
                                        tb_height() - 1};
  WidgetDirectoryPane(&kDirectoryPoints, &state->current_directory,
                      &state->theme);
  WidgetReaderPane(&kReaderPoints, &state->current_directory, &state->theme);

  if (state->active_mode == kModeHelp) {
    ScreenBrightness(75);
    struct widget_points kHelpPoints = {2, tb_width() - 2, 2, tb_height() - 3};
    WidgetHelpPane(&kHelpPoints, &state->theme);
  }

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
  err = ParseDirectory(&view, argc == 1 ? "." : argv[1]);
  if (err != 0) {
    tb_shutdown();
    return err;
  }

  char vim_buf[VIM_BUF_LEN] = "";
  VimActionState vim_state = kActionParseNone;
  char search_buf[VIM_BUF_LEN] = "";
  ActiveMode active_mode = kModeNormal;
  bool search_valid = true;

  AppState state = {.current_directory = view,
                    .theme = theme,
                    .vim_buf = vim_buf,
                    .vim_state = vim_state,
                    .search_buf = search_buf,
                    .search_valid = search_valid,
                    .active_mode = active_mode};

  while (1) {
    DrawTui(&state);
    HandleEvents(&state);
  }
}
