#include "vole.h"

bool ApplyNavCommand(BufNav* nav, const VimCommand* command) {
  int count = (command->count == 0) ? 1 : command->count;
  int target_row;
  switch (command->type) {
    case kCommandLineDown:
      target_row = nav->cursor_row + count;
      break;

    case kCommandLineUp:
      target_row = nav->cursor_row - count;
      break;

    case kCommandFirstLine:
      target_row = 0;
      break;

    case kCommandNamedLine:
      target_row = (command->count == 0) ? nav->row_count : command->count - 1;
      break;

    case kCommandNextSearch:
      target_row = nav->cursor_row;
      while (count > 0) {
        target_row = FindNextIndex(nav->search_matches, target_row);
        count--;
      }
      if (target_row == -1) {
        target_row = nav->cursor_row;  // Find failed, do nothing
      }
      break;

    case kCommandPrevSearch:
      target_row = nav->cursor_row;
      while (count > 0) {
        target_row = FindPrevIndex(nav->search_matches, target_row);
        count--;
      }
      if (target_row == -1) {
        target_row = nav->cursor_row;  // Find failed, do nothing
      }
      break;

    default:
      return false;
  }
  // Clamp to the array bounds
  target_row = MAX(0, MIN(target_row, nav->row_count - 1));
  nav->cursor_row = target_row;
  return true;
}
