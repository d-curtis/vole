#include "vole.h"

// Loads the contents of a directory into a DirectoryView struct.
// Args:
//  DirectoryView *view:  Pointer to the DirectoryView to populate.
//  const char *path:     Path of the directory to parse.
// Returns:
//  int: 0 on success, -1 on failure.
int ParseDirectory(DirectoryView* view, const char* path) {
  char* real_path = realpath(path, NULL);
  if (real_path == NULL) {
    return -1;
  }
  DIR* dir = opendir(real_path);
  if (!dir) {
    free(real_path);
    return -1;
  }

  DirectoryElement* elements = NULL;

  struct dirent* entry;
  while ((entry = readdir(dir)) != NULL) {
    struct stat el_stat = {0};
    const int kDirfd = dirfd(dir);
    int err = fstatat(kDirfd, entry->d_name, &el_stat, 0);
    if (err != 0) {
      // Retry with AT_SYMLINK_NOFOLLOW
      int err = fstatat(kDirfd, entry->d_name, &el_stat, AT_SYMLINK_NOFOLLOW);
      if (err != 0) {
        // uhhhh
      }
    }
    DirectoryElement el = {
        S_ISDIR(el_stat.st_mode) ? kDirectory : kFile,
        strdup(entry->d_name),
        el_stat
    };
    arrput(elements, el);
  }
  closedir(dir);

  BufNav nav = {0, 0, arrlen(elements), NULL};

  view->directory_name = real_path;
  view->nav = nav;
  view->elements = elements;
  view->sort_type = kSortName;
  view->sort_flags = kSortFlagDirectoriesFirst;
  view->sort_changed = false;

  SortDirectoryView(view);

  return 0;
}

// Frees the memory allocated for a DirectoryView struct.
// Args:
//  DirectoryView *view:  Pointer to the DirectoryView to free.
void FreeDirectory(DirectoryView* view) {
  for (int i = 0; i < arrlen(view->elements); i++) {
    free(view->elements[i].element_name);
  }
  arrfree(view->elements);
  arrfree(view->nav.search_matches);
  free((void*)view->directory_name);
}

// Create a new DirectoryView and, if it's all chill,
// free the old one before swapping it in.
// Args:
//  DirectoryView *cur_view:  Pointer to the currently loaded view
//  const char *new_dir:      String of the child directory to move to
// Returns: 0 if ok, else result from `ParseDirectory`
//
// TODO: Maybe we should just take the abs path here, allowing us to jump to
//      arbitrary places, maybe through a vim :command later
//
int ChangeDirectory(DirectoryView* cur_view, const char* new_dir) {
  DirectoryView next_view = {0};
  size_t next_path_size = strlen(cur_view->directory_name) + strlen(new_dir) + 2;
  char next_path[next_path_size];

  snprintf(next_path, next_path_size, "%s/%s", cur_view->directory_name, new_dir);

  int result = ParseDirectory(&next_view, next_path);
  if (result != 0) {
    return result;
  }

  // Apply old view's sort parameters
  next_view.sort_type = cur_view->sort_type;
  next_view.sort_flags = cur_view->sort_flags;
  SortDirectoryView(&next_view);

  // Set the cursor to the directory we came from when moving up in the tree
  char tmp_abs_path[PATH_MAX];
  for (int i = 0; i < arrlen(next_view.elements); i++) {
    snprintf(
        tmp_abs_path,
        PATH_MAX,
        "%s%s%s",
        next_view.directory_name,
        (strcmp(next_view.directory_name, "/") == 0) ? "" : "/",
        next_view.elements[i].element_name
    );
    if (strcmp(tmp_abs_path, cur_view->directory_name) == 0) {
      next_view.nav.cursor_row = i;
      break;
    }
  }

  FreeDirectory(cur_view);
  *cur_view = next_view;

  return 0;
}
