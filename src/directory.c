#include "dcfm.h"

// Loads the contents of a directory into a DirectoryView struct.
// Args:
//  DirectoryView *view:  Pointer to the DirectoryView to populate.
//  const char *path:     Path of the directory to parse.
// Returns:
//  int: 0 on success, -1 on failure.
int ParseDirectory(DirectoryView *view, const char *path) {
  DIR *dir = opendir(path);
  if (!dir) {
    return -1;
  }

  DirectoryElement *elements = NULL;

  struct dirent *entry;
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
    DirectoryElement el = {entry->d_type == DT_DIR ? kDirectory : kFile,
                           strdup(entry->d_name), el_stat};
    arrput(elements, el);
  }
  closedir(dir);

  view->directory_name = path;
  view->selected_index = 0;
  view->elements = elements;

  return 0;
}

// Frees the memory allocated for a DirectoryView struct.
// Args:
//  DirectoryView *view:  Pointer to the DirectoryView to free.
void FreeDirectory(DirectoryView *view) {
  for (int i = 0; i < arrlen(view->elements); i++) {
    free(view->elements[i].element_name);
  }
  arrfree(view->elements);
}
