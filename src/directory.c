#include "vole.h"

// ------------------------------------------------------------------------------------------------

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
    char element_path[PATH_MAX];
    snprintf(
        element_path,
        PATH_MAX,
        "%s%s%s",
        real_path,
        (strcmp(real_path, "/") == 0) ? "" : "/",
        entry->d_name
    );
    DirectoryElement el = {
        .element_type = S_ISDIR(el_stat.st_mode) ? kDirectory : kFile,
        .element_name = strdup(entry->d_name),
        .full_path = strdup(element_path),
        .element_stat = el_stat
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

// ------------------------------------------------------------------------------------------------

void FreeDirectory(DirectoryView* view) {
  for (int i = 0; i < arrlen(view->elements); i++) {
    free(view->elements[i].element_name);
    free(view->elements[i].full_path);
  }
  arrfree(view->elements);
  arrfree(view->nav.search_matches);
  free((void*)view->directory_name);
}

// ------------------------------------------------------------------------------------------------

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
