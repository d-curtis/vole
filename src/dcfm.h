#ifndef DCFM_H
#define DCFM_H

// ----- [ std headers ]
#include <dirent.h>
#include <grp.h>
#include <locale.h>
#include <pwd.h>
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
  const char *directory_name;
  int selected_index;
  DirectoryElement *elements;
} DirectoryView;

typedef struct {
  DirectoryView current_directory;
  Theme theme;
} AppState;

// ----- [ main.c ]
void FreeDirectory(DirectoryView *);
int ParseDirectory(DirectoryView *, const char *);

// ----- [ widgets.c ]
int PrintTruncated(int, int, int, uintattr_t, uintattr_t, const char *);
int CountDigits(int);
void HumanReadableSize(off_t, char *, size_t);
void WidgetDirectoryPane(struct widget_points *, DirectoryView *, Theme *);
void WidgetReaderPane(struct widget_points *, DirectoryView *, Theme *);
void WidgetStatusLine(const char *, Theme *);

// ----- [ events.c ]
void HandleEvents(AppState *);

#endif
