#ifndef DCFM_H
#define DCFM_H

#include "theme_ayu_mirage.h"

#include <dirent.h>
#include <grp.h>
#include <locale.h>
#include <pwd.h>
#include <stb_ds.h>
#include <stdio.h>

#include <termbox2.h>
#include <widgets.h>

#define MIN(a, b) ((a < b) ? a : b)
#define MAX(a, b) ((a > b) ? a : b)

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

#endif
