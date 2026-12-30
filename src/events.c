#include "vole.h"

// ------------------------------------------------------------------------------------------------

typedef struct {
  const char* key_code;
  VimCommandType command_type;
} VimCommandBinding;

static const VimCommandBinding kCommandBindings[] = {
    {"j", kCommandLineDown},
    {"k", kCommandLineUp},
    {"G", kCommandNamedLine},
    {"gg", kCommandFirstLine},
    {"l", kCommandMoveRight},
    {"h", kCommandMoveLeft},
    {"n", kCommandNextSearch},
    {"N", kCommandPrevSearch},
    {"sn", kCommandSortName},
    {"sm", kCommandSortModified},
    {"ss", kCommandSortSize},
    {"se", kCommandSortExtension},
    {"sr", kCommandSortToggleReverse},
    {"sd", kCommandSortToggleDirectoriesFirst}
};

static const size_t kCommandBindingCount = sizeof kCommandBindings / sizeof kCommandBindings[0];

// ------------------------------------------------------------------------------------------------

// Crawl through a command attempting to match it to a `VimCommandType` through
// the `VimCommandBinding` table. Args:
//  const char *command_str: The string to match with
//  VimCommandType *command_type: Pointer to the result to populate
//
// Returns:
//  kActionParseNone: Empty string
//  kActionParsePending: command_str is partial match on >=1 entry in the LUT
//  kActionParseComplete: command_str is a complete match
//  kActionParseInvalid: command_str does not match any known entries in the LUT
static VimActionState LookupCommandBinding(const char* command_str, VimCommandType* command_type) {
  // Reset
  *command_type = kCommandNone;

  // Empty string
  if (command_str[0] == '\0') {
    return kActionParseNone;
  }

  // Complete match?
  for (size_t i = 0; i < kCommandBindingCount; i++) {
    if (strcmp(kCommandBindings[i].key_code, command_str) == 0) {
      *command_type = kCommandBindings[i].command_type;
      return kActionParseComplete;
    }
  }

  // Partial match?
  for (size_t i = 0; i < kCommandBindingCount; i++) {
    if (strncmp(kCommandBindings[i].key_code, command_str, strlen(command_str)) == 0) {
      return kActionParsePending;
    }
  }

  return kActionParseInvalid;
}

// ------------------------------------------------------------------------------------------------

void ApplySearch(AppState* state) {
  if (state->search_buf[0] == '\0') {
    arrfree(state->current_directory.nav.search_matches);
    state->search_valid = true;
    return;
  }

  int re_err = 0;
  SearchMatch* re_matches =
      FindElementsByName(&state->current_directory, state->search_buf, &re_err, 0);
  if (re_err != 0) {
    state->search_valid = false;
  } else {
    state->search_valid = true;
    arrfree(state->current_directory.nav.search_matches);
    state->current_directory.nav.search_matches = re_matches;
  }
}

// ------------------------------------------------------------------------------------------------

void ApplyVimCommand(AppState* state, const VimCommand* command) {
  int count = (command->count == 0) ? 1 : command->count;
  int target_index;

  const int last_valid_idx = arrlen(state->current_directory.elements) - 1;
  switch (command->type) {
    case kCommandLineDown:
      target_index = state->current_directory.nav.cursor_row + count;
      break;

    case kCommandLineUp:
      target_index = state->current_directory.nav.cursor_row - count;
      break;

    case kCommandFirstLine:
      target_index = 0;
      break;

    case kCommandNamedLine:
      target_index = (command->count == 0) ? last_valid_idx : command->count - 1;
      break;

    case kCommandMoveLeft:
      target_index = -1;
      ChangeDirectory(&state->current_directory, "..");
      break;

    case kCommandMoveRight:
      target_index = -1;
      ChangeDirectory(
          &state->current_directory,
          state->current_directory.elements[state->current_directory.nav.cursor_row].element_name
      );
      break;

    case kCommandNextSearch:
      target_index = state->current_directory.nav.cursor_row;
      while (count > 0) {
        target_index = FindNextIndex(state->current_directory.nav.search_matches, target_index);
        count--;
      }
      break;

    case kCommandPrevSearch:
      target_index = state->current_directory.nav.cursor_row;
      while (count > 0) {
        target_index = FindPrevIndex(state->current_directory.nav.search_matches, target_index);
        count--;
      }
      break;

    case kCommandSortName:
      state->current_directory.sort_changed = state->current_directory.sort_type != kSortName;
      state->current_directory.sort_type = kSortName;
      target_index = state->current_directory.nav.cursor_row;  // No change
      break;

    case kCommandSortModified:
      state->current_directory.sort_changed = state->current_directory.sort_type != kSortModified;
      state->current_directory.sort_type = kSortModified;
      target_index = state->current_directory.nav.cursor_row;  // No change
      break;

    case kCommandSortSize:
      state->current_directory.sort_changed = state->current_directory.sort_type != kSortSize;
      state->current_directory.sort_type = kSortSize;
      target_index = state->current_directory.nav.cursor_row;  // No change
      break;

    case kCommandSortExtension:
      state->current_directory.sort_changed = state->current_directory.sort_type != kSortExtension;
      state->current_directory.sort_type = kSortExtension;
      target_index = state->current_directory.nav.cursor_row;  // No change
      break;

    case kCommandSortToggleReverse:
      state->current_directory.sort_changed = true;
      state->current_directory.sort_flags ^= kSortFlagReverse;
      target_index = state->current_directory.nav.cursor_row;  // No change
      break;

    case kCommandSortToggleDirectoriesFirst:
      state->current_directory.sort_changed = true;
      state->current_directory.sort_flags ^= kSortFlagDirectoriesFirst;
      target_index = state->current_directory.nav.cursor_row;  // No change
      break;

    case kCommandNone:
      target_index = state->current_directory.nav.cursor_row;  // No change
      break;
  }

  if (target_index != -1) {
    state->current_directory.nav.cursor_row = MAX(0, MIN(target_index, last_valid_idx));
  }

  if (state->current_directory.sort_changed) {
    // Remember current selection to restore it later
    const char* pre_sort_selection_name =
        state->current_directory.elements[state->current_directory.nav.cursor_row].element_name;

    // Apply new sort
    SortDirectoryView(&state->current_directory);

    if (arrlen(state->current_directory.nav.search_matches) > 0) {
      // A search is active, we need to re-render the matched indexes
      ApplySearch(state);
    }
    // Walk through the array to find the index of our previous selection
    for (int i = 0; i < arrlen(state->current_directory.elements); i++) {
      if (state->current_directory.elements[i].element_name == pre_sort_selection_name) {
        state->current_directory.nav.cursor_row = i;
        break;
      }
    }

    state->current_directory.sort_changed = false;
  }
}

// ------------------------------------------------------------------------------------------------

// Attempt to match an in-progress vim command, such as "5j", "gg", or "sn"
// Grammar:
//  command = [count] keys
//  count   = a digit 1-9, then optionally any other digits 0-9
//  keys    = any key_code in kCommandBindings: "j" | "gg" | "sn" | etc.
//
// Notes:
//  - Reads left to right, starts from the beginning on every call.
//  - A missing count is 0.
//  - Commands with no use for a count ignore it: "5sn" is the same as "sn".
//
// Args:
//  char * vim_buf: The buffer containing an in-progress command
//  VimCommand * command: A struct to populate
//
// Returns:
//  kActionParseNone:      The buffer is empty.
//  kActionParsePending:   Valid so far, but needs more keys
//  kActionParseComplete:  A complete match
//  kActionParseInvalid:   Can never become a valid command: "gx"
VimActionState ParseVimGrammar(const char* vim_buf, VimCommand* command) {
  if (vim_buf[0] == '0') {
    return kActionParseInvalid;
  }
  const char* command_buf = vim_buf;

  // Dance over any leading digits
  command->count = 0;
  while (isdigit(*command_buf)) {
    command->count = MIN(command->count * 10 + (*command_buf - '0'), 99999);
    command_buf++;
  }

  VimActionState command_parse = LookupCommandBinding(command_buf, &command->type);

  if (command_parse == kActionParseNone && (command_buf != vim_buf)) {
    // No command yet, but we did read a count, so override as pending and wait
    // for more
    command_parse = kActionParsePending;
  }

  return command_parse;
}

// ------------------------------------------------------------------------------------------------

static void HandleKeyNormal(AppState* state, struct tb_event* event) {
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
      arrfree(state->current_directory.nav.search_matches);
      break;

    case '?':
      state->active_mode = kModeHelp;
      break;

    case 0:
      // No event.ch, it's a special key
      switch (event->key) {
        case TB_KEY_CTRL_D:
          state->current_directory.nav.cursor_row =
              MIN(state->current_directory.nav.cursor_row + 10,
                  arrlen(state->current_directory.elements) - 1);
          break;

        case TB_KEY_CTRL_U:
          state->current_directory.nav.cursor_row =
              MAX(state->current_directory.nav.cursor_row - 10, 0);
          break;

        case TB_KEY_ESC:
          // Reset vim command
          state->vim_buf[0] = '\0';
          state->active_mode = kModeNormal;
          // Reset search
          arrfree(state->current_directory.nav.search_matches);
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

  // Process any changes to the vim command buffer
  VimCommand command = {0};
  state->vim_state = ParseVimGrammar(state->vim_buf, &command);
  switch (state->vim_state) {
    case kActionParseComplete:
      ApplyVimCommand(state, &command);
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

// ------------------------------------------------------------------------------------------------

static void HandleKeySearching(AppState* state, struct tb_event* event) {
  size_t search_buf_len = strlen(state->search_buf);
  switch (event->key) {
    case TB_KEY_ESC:
      // Reset vim command
      state->active_mode = kModeNormal;
      arrfree(state->current_directory.nav.search_matches);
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
      int next_index = FindNextIndex(
          state->current_directory.nav.search_matches,
          state->current_directory.nav.cursor_row
      );
      if (!state->search_valid) {
        // Clear highlights
        arrfree(state->current_directory.nav.search_matches);
        // Don't jump
        next_index = -1;
      }
      if (next_index >= 0) {
        state->current_directory.nav.cursor_row = next_index;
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

  ApplySearch(state);
}

// ------------------------------------------------------------------------------------------------

static void HandleKeyHelp(AppState* state, struct tb_event* event) {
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

// ------------------------------------------------------------------------------------------------

// Poll for events and process them, updating AppState accordingly.
// Args:
//  AppState *state:  Pointer to the AppState to update.
void HandleEvents(AppState* state) {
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
