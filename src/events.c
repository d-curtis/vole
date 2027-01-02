#include "vole.h"

// ------------------------------------------------------------------------------------------------

static void VlShutdown(AppState* state) {
  tb_shutdown();
  FreeTextView(&state->file_preview);
  FreeDirectory(&state->current_directory);
  exit(0);
}

// ------------------------------------------------------------------------------------------------

static BufNav* FocusedNav(AppState* state) {
  switch (state->pane_focus) {
    case kFocusDirectory:
      return &state->current_directory.nav;
    case kFocusPreview:
      return &state->file_preview.nav;
  }
}

// ------------------------------------------------------------------------------------------------

void ApplySearch(AppState* state) {
  if (state->pane_focus == kFocusPreview) {
    return;  // TODO: Write a preview-pane search function equivalent to FindElementsByName
  }

  BufNav* nav = FocusedNav(state);
  if (state->search_buf[0] == '\0') {
    arrfree(nav->search_matches);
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
    arrfree(nav->search_matches);
    nav->search_matches = re_matches;
  }
}

// ------------------------------------------------------------------------------------------------

static void ApplySort(AppState* state) {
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

// ------------------------------------------------------------------------------------------------

static void ApplyVimCommandDirectoryFocus(AppState* state, const VimCommand* command) {
  switch (command->type) {
    case kCommandMoveLeft:
      ChangeDirectory(&state->current_directory, "..");
      break;

    case kCommandMoveRight:
      ChangeDirectory(
          &state->current_directory,
          state->current_directory.elements[state->current_directory.nav.cursor_row].element_name
      );
      break;

    case kCommandSortName:
      state->current_directory.sort_changed = state->current_directory.sort_type != kSortName;
      state->current_directory.sort_type = kSortName;
      break;

    case kCommandSortModified:
      state->current_directory.sort_changed = state->current_directory.sort_type != kSortModified;
      state->current_directory.sort_type = kSortModified;
      break;

    case kCommandSortSize:
      state->current_directory.sort_changed = state->current_directory.sort_type != kSortSize;
      state->current_directory.sort_type = kSortSize;
      break;

    case kCommandSortExtension:
      state->current_directory.sort_changed = state->current_directory.sort_type != kSortExtension;
      state->current_directory.sort_type = kSortExtension;
      break;

    case kCommandSortToggleReverse:
      state->current_directory.sort_changed = true;
      state->current_directory.sort_flags ^= kSortFlagReverse;
      break;

    case kCommandSortToggleDirectoriesFirst:
      state->current_directory.sort_changed = true;
      state->current_directory.sort_flags ^= kSortFlagDirectoriesFirst;
      break;

    case kCommandNone:
      break;

    default:
      break;
  }

  if (state->current_directory.sort_changed) {
    ApplySort(state);
  }
}

// ------------------------------------------------------------------------------------------------

static void ApplyVimCommandPreview(AppState* state, const VimCommand* command) {}

// ------------------------------------------------------------------------------------------------

void ApplyVimCommand(AppState* state, const VimCommand* command) {
  if (ApplyNavCommand(FocusedNav(state), command)) {
    return;
  }
  switch (state->pane_focus) {
    case kFocusDirectory:
      ApplyVimCommandDirectoryFocus(state, command);
      break;
    case kFocusPreview:
      ApplyVimCommandPreview(state, command);
      break;
  }
}

// ------------------------------------------------------------------------------------------------

static void HandleKeyNormal(AppState* state, struct tb_event* event) {
  size_t vim_buf_len = strlen(state->vim_buf);
  VimCommand tmp_command = {0};
  BufNav* nav = FocusedNav(state);
  switch (event->ch) {
    case 'q':
      VlShutdown(state);
      break;

    case '/':
      state->vim_buf[0] = '\0';
      state->search_buf[0] = '\0';
      state->active_mode = kModeSearching;
      arrfree(nav->search_matches);
      break;

    case '?':
      state->active_mode = kModeHelp;
      break;

    case 0:
      // No event.ch, it's a special key
      switch (event->key) {
        case TB_KEY_TAB:
          state->pane_focus =
              (state->pane_focus == kFocusDirectory) ? kFocusPreview : kFocusDirectory;
          state->vim_buf[0] = '\0';
          break;

        case TB_KEY_CTRL_D:
          tmp_command.count = 10;
          tmp_command.type = kCommandLineDown;
          ApplyNavCommand(nav, &tmp_command);
          break;

        case TB_KEY_CTRL_U:
          tmp_command.count = 10;
          tmp_command.type = kCommandLineUp;
          ApplyNavCommand(nav, &tmp_command);
          break;

        case TB_KEY_ESC:
          // Reset vim command
          state->vim_buf[0] = '\0';
          state->active_mode = kModeNormal;
          // Reset search
          arrfree(nav->search_matches);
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
  BufNav* nav = FocusedNav(state);
  switch (event->key) {
    case TB_KEY_ESC:
      // Reset vim command
      state->active_mode = kModeNormal;
      arrfree(nav->search_matches);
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
      int next_index = FindNextIndex(nav->search_matches, nav->cursor_row);
      if (!state->search_valid) {
        // Clear highlights
        arrfree(nav->search_matches);
        // Don't jump
        next_index = -1;
      }
      if (next_index >= 0) {
        nav->cursor_row = next_index;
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
