#include "dcfm.h"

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
