#ifndef DCFM_H
#define DCFM_H

// ----- [ std headers ]
#include <ctype.h>
#include <dirent.h>
#include <grp.h>
#include <limits.h>
#include <locale.h>
#include <pwd.h>
#include <regex.h>
#include <stb_ds.h>
#include <stdio.h>

// ----- [ external headers ]
#include <termbox2.h>
#include <widgets.h>

// ----- [ local headers ]
#include "theme_ayu_mirage.h"

// ----- [ macros ]
#define MIN(a, b) ((a < b) ? a : b)
#define MAX(a, b) ((a > b) ? a : b)

// ----- [ types ]
// -- UI enums
typedef enum { kTruncateLeft, kTruncateRight } TruncateSide;

// -- Vim Actions
typedef enum { kModeNormal, kModeSearching, kModeHelp } ActiveMode;
typedef enum {
  kActionParseNone,
  kActionParsePending,
  kActionParseComplete,
  kActionParseInvalid
} VimActionState;
typedef enum {
  kCommandNone,
  kCommandLineUp,
  kCommandLineDown,
  kCommandFirstLine,
  kCommandNamedLine,
  kCommandMoveRight,
  kCommandMoveLeft,
  kCommandNextSearch,
  kCommandPrevSearch,
  kCommandSortName,
  kCommandSortModified,
  kCommandSortSize,
  kCommandSortExtension,
  kCommandSortToggleReverse,
  kCommandSortToggleDirectoriesFirst,
} VimCommandType;

typedef struct {
  int count;  // 0 if not given
  VimCommandType type;
} VimCommand;

// -- Directory data
typedef enum {
  kSortName,
  kSortModified,
  kSortSize,
  kSortExtension,
} SortType;

typedef enum {
  kSortFlagDirectoriesFirst = 1 << 0,
  kSortFlagReverse = 1 << 1,
} SortFlags;

typedef enum {
  kFile,
  kDirectory,
} DirectoryElementType;

typedef struct {
  DirectoryElementType element_type;
  char* element_name;
  struct stat element_stat;
} DirectoryElement;

typedef struct {
  char* directory_name;
  int selected_index;
  DirectoryElement* elements;
  int* search_matches;
  SortType sort_type;
  SortFlags sort_flags;
  bool sort_changed;
} DirectoryView;

// -- UI
typedef struct {
  int row;
  int col_start;
  int col_end;
} SearchMatch;

typedef struct {
  int cursor_row;
  int cursor_col;
  int row_count;
  SearchMatch* search_matches;
} BufNav;

typedef struct {
  BufNav nav;
  char* title;
  char* text;
  char** lines;
} TextView;

// -- Icons
typedef struct {
  uint32_t glyph;   // Unicode code point, ready for tb_set_cell
  IconColor color;  // index into Theme.icon_colors
} FileIcon;

// -- App global model
#define VIM_BUF_LEN 32
typedef struct {
  DirectoryView current_directory;
  Theme theme;
  char* vim_buf;  // in-progress vim command
  VimActionState vim_state;
  char* search_buf;
  bool search_valid;
  ActiveMode active_mode;
} AppState;

// ----- [ directory.c ]
void FreeDirectory(DirectoryView*);
int ParseDirectory(DirectoryView*, const char*);
int ChangeDirectory(DirectoryView*, const char*);

// ----- [ tui_helpers.c ]
int PrintTruncated(int, int, int, uintattr_t, uintattr_t, const char*, TruncateSide);
int CountDigits(int);
void HumanReadableSize(off_t, char*, size_t);
int SortTypeToString(char*, SortType, SortFlags);
void ScreenBrightness(int);
void DrawBorderText(const char*, int, int, int, Theme*);
void DrawDirectoryElementRow(DirectoryView*, int, int, int, int, Theme*);

// ----- [ tui_panes.c ]
void WidgetDirectoryPane(struct widget_points*, DirectoryView*, Theme*);
void WidgetReaderPane(struct widget_points*, DirectoryView*, Theme*);
void WidgetStatusLine(const char*, VimActionState, const char*, ActiveMode, bool, Theme*);
void WidgetHelpPane(struct widget_points*, Theme*);

// ----- [ nerdfont.c ]
FileIcon LookupFileIcon(const char*, DirectoryElementType);

// ----- [ events.c ]
VimActionState ParseVimGrammar(const char*, VimCommand*);
void HandleEvents(AppState*);

// ----- [ search.c ]
int* FindElementsByName(DirectoryView*, const char*, int*, int);
int FindNextIndex(int*, int);
int FindPrevIndex(int*, int);

// ----- [ sort.c ]
void SortDirectoryView(DirectoryView*);

#endif
