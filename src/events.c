#include "vole.h"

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

static const VimMotionBinding kMotionBindings[] = {
    {"j", kMotionLineDown},   {"k", kMotionLineUp},    {"G", kMotionNamedLine},
    {"gg", kMotionFirstLine}, {"l", kMotionMoveRight}, {"h", kMotionMoveLeft},
    {"n", kMotionNextSearch}, {"N", kMotionPrevSearch}};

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

void ApplyVimMoveAction(AppState *state, const VimAction *action) {
  int count = (action->motion_count == 0) ? 1 : action->motion_count;
  int target_index;

  const int last_valid_idx = arrlen(state->current_directory.elements) - 1;
  switch (action->motion_type) {

  case kMotionLineDown:
    target_index = state->current_directory.selected_index + count;
    break;

  case kMotionLineUp:
    target_index = state->current_directory.selected_index - count;
    break;

  case kMotionFirstLine:
    target_index = 0;
    break;

  case kMotionNamedLine:
    target_index =
        (action->motion_count == 0) ? last_valid_idx : action->motion_count - 1;
    break;

  case kMotionMoveLeft:
    target_index = -1;
    ChangeDirectory(&state->current_directory, "..");
    break;

  case kMotionMoveRight:
    target_index = -1;
    ChangeDirectory(&state->current_directory,
                    state->current_directory
                        .elements[state->current_directory.selected_index]
                        .element_name);
    break;

  case kMotionNextSearch:
    target_index = state->current_directory.selected_index;
    while (count > 0) {
      target_index =
          FindNextIndex(state->current_directory.search_matches, target_index);
      count--;
    }
    break;

  case kMotionPrevSearch:
    target_index = state->current_directory.selected_index;
    while (count > 0) {
      target_index =
          FindPrevIndex(state->current_directory.search_matches, target_index);
      count--;
    }
    break;

  case kMotionNone:
    target_index = state->current_directory.selected_index; // No change
    break;
  }

  if (target_index != -1) {
    state->current_directory.selected_index =
        MAX(0, MIN(target_index, last_valid_idx));
  }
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
        MIN(action->motion_count * 10 + (*motion_buf - '0'), 99999);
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

static void HandleKeyNormal(AppState *state, struct tb_event *event) {
  size_t vim_buf_len = strlen(state->vim_buf);
  switch (event->ch) {

  case 'q':
    tb_shutdown();
    FreeDirectory(&state->current_directory);
    exit(0);

  case '/':
    state->vim_buf[0] = '\0';
    state->search_buf[0] = '\0';
    state->active_mode = kModeSearching;
    arrfree(state->current_directory.search_matches);
    break;

  case '?':
    state->active_mode = kModeHelp;
    break;

  case 0:
    // No event.ch, it's a special key
    switch (event->key) {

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
      state->active_mode = kModeNormal;
      // Reset search
      arrfree(state->current_directory.search_matches);
      break;
    }
    break;

  default:
    if (vim_buf_len < VIM_BUF_LEN - 1) {
      state->vim_buf[vim_buf_len] = event->ch;
      state->vim_buf[vim_buf_len + 1] = '\0';
    }
    break;
  }

  // Process any changes to the vim motion buffer
  VimAction action = {0};
  state->vim_state = ParseVimGrammar(state->vim_buf, &action);
  switch (state->vim_state) {
  case kActionParseComplete:
    ApplyVimMoveAction(state, &action);
    state->vim_state = kActionParseNone;
    state->vim_buf[0] = '\0';
    break;
  case kActionParseInvalid:
    state->vim_state = kActionParseNone;
    state->vim_buf[0] = '\0';
    break;
  case kActionParseNone:
    break;
  case kActionParsePending:
    break;
  }
}

static void HandleKeySearching(AppState *state, struct tb_event *event) {
  size_t search_buf_len = strlen(state->search_buf);
  switch (event->key) {
  case TB_KEY_ESC:
    // Reset vim motion
    state->active_mode = kModeNormal;
    arrfree(state->current_directory.search_matches);
    state->search_buf[0] = '\0';
    break;

  case TB_KEY_BACKSPACE:
  case TB_KEY_BACKSPACE2:
    if (search_buf_len > 0) {
      state->search_buf[search_buf_len - 1] = '\0';
    } else {
      state->active_mode = kModeNormal;
    }
    break;

  case TB_KEY_ENTER: {
    int next_index = FindNextIndex(state->current_directory.search_matches,
                                   state->current_directory.selected_index);
    if (!state->search_valid) {
      // Clear highlights
      arrfree(state->current_directory.search_matches);
      // Don't jump
      next_index = -1;
    }
    if (next_index >= 0) {
      state->current_directory.selected_index = next_index;
    }
    // Return to normal mode, then use n/N to cycle.
    state->active_mode = kModeNormal;
    break;
  }
  case 0:
    if (search_buf_len < VIM_BUF_LEN - 1) {
      state->search_buf[search_buf_len] = event->ch;
      state->search_buf[search_buf_len + 1] = '\0';
    }
    break;
  }

  // Process any changes to the search buffer
  if (state->search_buf[0] == '\0') {
    arrfree(state->current_directory.search_matches);
    state->search_valid = true;
    return;
  }

  int re_err = 0;
  int *re_matches = FindElementsByName(&state->current_directory,
                                       state->search_buf, &re_err, 0);
  if (re_err != 0) {
    state->search_valid = false;
  } else {
    state->search_valid = true;
    arrfree(state->current_directory.search_matches);
    state->current_directory.search_matches = re_matches;
  }
}

static void HandleKeyHelp(AppState *state, struct tb_event *event) {
  switch (event->key) {
  case TB_KEY_ESC:
    state->active_mode = kModeNormal;
    break;
  case 0:
    switch (event->ch) {
    case '?':
      state->active_mode = kModeNormal;
      break;
    case 'q':
      state->active_mode = kModeNormal;
      break;
    }
  }
}

// Poll for events and process them, updating AppState accordingly.
// Args:
//  AppState *state:  Pointer to the AppState to update.
void HandleEvents(AppState *state) {
  struct tb_event event;
  tb_poll_event(&event);
  if (event.type == TB_EVENT_KEY) {
    switch (state->active_mode) {
    case kModeNormal:
      HandleKeyNormal(state, &event);
      break;
    case kModeSearching:
      HandleKeySearching(state, &event);
      break;
    case kModeHelp:
      HandleKeyHelp(state, &event);
      break;
    }
  }
}
