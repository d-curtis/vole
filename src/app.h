#ifndef VOLE_APP_H
#define VOLE_APP_H

#include <stdbool.h>

#include "command.h"
#include "directory.h"
#include "text_view.h"
#include "theme.h"

typedef enum { kModeNormal, kModeSearching, kModeHelp } ActiveMode;
typedef enum { kFocusDirectory, kFocusPreview } PaneFocus;

#define VIM_BUF_LEN 32
typedef struct {
  DirectoryView current_directory;
  TextView file_preview;
  Theme theme;
  char* vim_buf;  // in-progress vim command
  VimActionState vim_state;
  char* search_buf;   // TODO: Move this into views
  bool search_valid;  // ...
  ActiveMode active_mode;
  PaneFocus pane_focus;
} AppState;

#endif
