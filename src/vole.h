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
  kActionNone,
  kActionDelete,
  kActionYank,
  kActionChange
} VimActionType;
typedef enum {
  kMotionNone,
  kMotionLineUp,
  kMotionLineDown,
  kMotionFirstLine,
  kMotionNamedLine,
  kMotionMoveRight,
  kMotionMoveLeft,
  kMotionNextSearch,
  kMotionPrevSearch,
} VimMotionType;

typedef struct {
  int action_count;
  VimActionType action_type;
  int motion_count;
  VimMotionType motion_type;
} VimAction;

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
  char *element_name;
  struct stat element_stat;
} DirectoryElement;

typedef struct {
  char *directory_name;
  int selected_index;
  DirectoryElement *elements;
  int *search_matches;
  SortType sort_type;
  SortFlags sort_flags;
} DirectoryView;

// -- Icons
typedef struct {
  uint32_t glyph;  // Unicode code point, ready for tb_set_cell
  IconColor color; // index into Theme.icon_colors
} FileIcon;

// -- App global model
#define VIM_BUF_LEN 32
typedef struct {
  DirectoryView current_directory;
  Theme theme;
  char *vim_buf; // in-progress vim motion
  VimActionState vim_state;
  char *search_buf;
  bool search_valid;
  ActiveMode active_mode;
} AppState;

// ----- [ directory.c ]
void FreeDirectory(DirectoryView *);
int ParseDirectory(DirectoryView *, const char *);
int ChangeDirectory(DirectoryView *, const char *);

// ----- [ widgets.c ]
int PrintTruncated(int, int, int, uintattr_t, uintattr_t, const char *,
                   TruncateSide);
int CountDigits(int);
void HumanReadableSize(off_t, char *, size_t);
void WidgetDirectoryPane(struct widget_points *, DirectoryView *, Theme *);
void WidgetReaderPane(struct widget_points *, DirectoryView *, Theme *);
void WidgetStatusLine(const char *, VimActionState, const char *, ActiveMode,
                      bool, Theme *);
void WidgetHelpPane(struct widget_points *, Theme *);
void ScreenBrightness(int);

// ----- [ nerdfont.c ]
FileIcon LookupFileIcon(const char *, DirectoryElementType);

// ----- [ events.c ]
VimActionState ParseVimGrammar(const char *, VimAction *);
void HandleEvents(AppState *);

// ----- [ search.c ]
int *FindElementsByName(DirectoryView *, const char *, int *, int);
int FindNextIndex(int *, int);
int FindPrevIndex(int *, int);

#endif
