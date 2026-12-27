#include "dcfm.h"

typedef struct {
  const char *key_code;
  VimActionType action_type;
} VimActionBinding;

static const VimActionBinding kActionBindings[] = {
    {"d", kActionDelete}, {"y", kActionYank}, {"c", kActionChange}};

static const size_t kActionBindingCount =
    sizeof kActionBindings / sizeof kActionBindings[0];

typedef struct {
  const char *key_code;
  VimMotionType motion_type;
} VimMotionBinding;

static const VimMotionBinding kMotionBindings[] = {{"j", kMotionLineDown},
                                                   {"k", kMotionLineUp},
                                                   {"G", kMotionLastLine},
                                                   {"gg", kMotionFirstLine}};

static const size_t kMotionBindingCount =
    sizeof kMotionBindings / sizeof kMotionBindings[0];

// Crawl through a motion attempting to match it to a `VimMotionType` through
// the `VimMotionBinding` table. Args:
//  const char *motion_str: The string to match with
//  VimMotionType *motion_type: Pointer to the result to populate
//
// Returns:
//  kActionParseNone: Empty string
//  kActionParsePending: motion_str is partial match on >=1 entry in the LUT
//  kActionParseComplete: motion_str is a complete match
//  kActionParseInvalid: motion_str does not match any known entries in the LUT
static VimActionState LookupMotionBinding(const char *motion_str,
                                          VimMotionType *motion_type) {
  // Reset
  *motion_type = kMotionNone;

  // Empty string
  if (motion_str[0] == '\0') {
    return kActionParseNone;
  }

  // Complete match?
  for (size_t i = 0; i < kMotionBindingCount; i++) {
    if (strcmp(kMotionBindings[i].key_code, motion_str) == 0) {
      *motion_type = kMotionBindings[i].motion_type;
      return kActionParseComplete;
    }
  }

  // Partial match?
  for (size_t i = 0; i < kMotionBindingCount; i++) {
    if (strncmp(kMotionBindings[i].key_code, motion_str, strlen(motion_str)) ==
        0) {
      return kActionParsePending;
    }
  }

  return kActionParseInvalid;
}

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
//  char * vim_buf: The buffer containing an in-progress command
//  struct VimAction * vim_action: A struct to populate
//
// Returns:
//  kActionParseNone:      The buffer is empty.
//  kActionParsePending:   Valid so far, but needs more keys
//  kActionParseComplete:  A complete match
//  kActionParseInvalid:   Can never become a valid command: "gx"
VimActionState ParseVimGrammar(const char *vim_buf, VimAction *action) {
  if (vim_buf[0] == '0') {
    return kActionParseInvalid;
  }
  const char *motion_buf = vim_buf;

  // Dance over any leading digits
  action->motion_count = 0;
  while (isdigit(*motion_buf)) {
    action->motion_count =
        MIN(action->motion_count * 10 + (*motion_buf - '0'), INT_MAX);
    motion_buf++;
  }

  VimActionState motion_parse =
      LookupMotionBinding(motion_buf, &action->motion_type);

  if (motion_parse == kActionParseNone && (motion_buf != vim_buf)) {
    // No motion yet, but we did read a count, so override as pending and wait
    // for more
    motion_parse = kActionParsePending;
  }

  return motion_parse;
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
  VimAction action = {0};
  state->vim_state = ParseVimGrammar(state->vim_buf, &action);
  // ... Do something with the struct
}
