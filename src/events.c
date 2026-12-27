#include "dcfm.h"

// Attempt to match an in-progress vim command, such as "5j", "gg", or "d3G"
// Grammar:
//  command = [count] motion
//          | [count] action [count] (motion | action)
//  count   = a digit 1-9, then optionally any other digits 0-9
//  action  = "d" | "y" | "c" etc.
//  motion  = "j" | "k" | "G" | "gg" | etc.
//
// Notes:
//  - Reads left to right, starts from the beginning on every call.
//  - A missing count is 0.
//  - Two counts multiple; "2d3j" is the same as "d6j".
//  - A repeated action applies to whole lines: "dd", "3dd".
//    The two letters must batch, so "dy" is invalid.
//
// Args:
//  char * vim_buf:                 The buffer containing the in-progress
//  command struct VimAction * vim_action:  A struct for this function to
//  populate
//
// Returns:
//  kActionNone:      The buffer is empty.
//  kActionPending:   Valid so far, but needs more keys
//  kActionComplete:  A complete match
//  kActionInvalid:   Can never become a valid command: "gx"
VimActionState ParseVimGrammar(char *vim_buf, VimAction action) {
  if (strlen(vim_buf) > 0) {
    return kActionPending;
  } else {
    return kActionNone;
  }
}

// Poll for events and process them, updating AppState accordingly.
// Args:
//  AppState *state:  Pointer to the AppState to update.
void HandleEvents(AppState *state) {
  struct tb_event event;
  tb_poll_event(&event);
  size_t vim_buf_len = strlen(state->vim_buf);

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
    case 0:
      // No event.ch, it's a special key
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
      case TB_KEY_ESC:
        // Reset vim motion
        state->vim_buf[0] = '\0';
        break;
      }

      break;
    default:
      if (vim_buf_len < VIM_BUF_LEN - 1) {
        state->vim_buf[vim_buf_len] = event.ch;
        state->vim_buf[vim_buf_len + 1] = '\0';
      }
    }
  }

  // Process any changes to the vim motion buffer
  VimAction action;
  state->vim_state = ParseVimGrammar(state->vim_buf, action);
  // ... Do something with the struct
}
