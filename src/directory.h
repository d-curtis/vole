#ifndef VOLE_DIRECTORY_H
#define VOLE_DIRECTORY_H

#include <stdbool.h>
#include <sys/stat.h>

#include "nav.h"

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
  char* full_path;
  struct stat element_stat;
} DirectoryElement;

typedef struct {
  BufNav nav;
  char* directory_name;
  DirectoryElement* elements;
  SortType sort_type;
  SortFlags sort_flags;
  bool sort_changed;
} DirectoryView;

// ------------------------------------------------------------------------------------------------

/// Loads the contents of a directory into a DirectoryView struct.
///
/// @param[out] view  The DirectoryView to populate.
/// @param path       Path of the directory to parse.
/// @return 0 on success, -1 on failure.
int ParseDirectory(DirectoryView* view, const char* path);

// ------------------------------------------------------------------------------------------------

/// Frees the memory allocated for a DirectoryView struct.
///
/// @param view  The DirectoryView to free.
void FreeDirectory(DirectoryView* view);

// ------------------------------------------------------------------------------------------------

/// Create a new DirectoryView and, if it's all chill,
/// free the old one before swapping it in.
///
/// TODO: Maybe we should just take the abs path here, allowing us to jump to
/// arbitrary places, maybe through a vim :command later
///
/// @param[in,out] cur_view  The currently loaded view
/// @param new_dir           The child directory to move to
/// @return 0 if ok, else result from `ParseDirectory`
int ChangeDirectory(DirectoryView* cur_view, const char* new_dir);

#endif
