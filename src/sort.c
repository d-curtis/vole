#include "vole.h"

// ===== ===== ===== ===== [Helpers]

static const char* ExtensionOf(const char* file_name) {
  int match_idx = 0;
  int ch_idx = 0;
  for (;;) {
    switch (file_name[ch_idx]) {
      case '.':
        match_idx = ch_idx + 1;
        break;
      case '\0':
        // Reached the end of the string, return pointer to the last match
        // or the start of the string if not found
        return &file_name[match_idx];
    }
    ch_idx++;
  }
}

// ===== ===== ===== ===== [Sort Functions]

static int SortAlphabetical(const void* a, const void* b) {
  const DirectoryElement* e1 = a;
  const DirectoryElement* e2 = b;
  return strcasecmp(e1->element_name, e2->element_name);
}

// ------------------------------------------------------------------------------------------------

static int SortExtension(const void* a, const void* b) {
  const DirectoryElement* e1 = a;
  const DirectoryElement* e2 = b;
  int diff = strcmp(ExtensionOf(e1->element_name), ExtensionOf(e2->element_name));
  if (diff == 0) {
    diff = SortAlphabetical(e1, e2);
  }
  return diff;
}

// ------------------------------------------------------------------------------------------------

static int SortModified(const void* a, const void* b) {
  const DirectoryElement* e1 = a;
  const DirectoryElement* e2 = b;
  if (e1->element_stat.st_mtime == e2->element_stat.st_mtime) {
    return SortAlphabetical(e1, e2);
  }
  return (e1->element_stat.st_mtime < e2->element_stat.st_mtime) ? 1 : -1;
}

// ------------------------------------------------------------------------------------------------

static int SortSize(const void* a, const void* b) {
  const DirectoryElement* e1 = a;
  const DirectoryElement* e2 = b;
  if (e1->element_stat.st_size == e2->element_stat.st_size) {
    return SortAlphabetical(e1, e2);
  }
  return (e1->element_stat.st_size < e2->element_stat.st_size) ? 1 : -1;
}

// ===== ===== ===== ===== [Entry Point]

void SortDirectoryView(DirectoryView* view) {
  int (*compare_func)(const void*, const void*) = NULL;
  int n = arrlen(view->elements);

  switch (view->sort_type) {
    case kSortName:
      compare_func = &SortAlphabetical;
      break;
    case kSortExtension:
      compare_func = &SortExtension;
      break;
    case kSortModified:
      compare_func = &SortModified;
      break;
    case kSortSize:
      compare_func = &SortSize;
      break;
  }

  qsort(view->elements, n, sizeof(DirectoryElement), compare_func);

  // -- FLAGS
  if (view->sort_flags & kSortFlagReverse) {
    for (int i = 0, j = n - 1; i < j; i++, j--) {
      DirectoryElement tmp = view->elements[i];
      view->elements[i] = view->elements[j];
      view->elements[j] = tmp;
    }
  }

  if ((view->sort_flags & kSortFlagDirectoriesFirst)) {
    // Split directories from files
    DirectoryElement* directories = {0};
    DirectoryElement* files = {0};
    for (int i = 0; i < arrlen(view->elements); i++) {
      if (view->elements[i].element_type == kDirectory) {
        arrput(directories, view->elements[i]);
      } else {
        arrput(files, view->elements[i]);
      }
    }

    // Overwrite the start of the view with directories, then files
    int view_idx = 0;
    for (int dir_i = 0; dir_i < arrlen(directories); dir_i++) {
      view->elements[view_idx++] = directories[dir_i];
    }
    for (int file_i = 0; file_i < arrlen(files); file_i++) {
      view->elements[view_idx++] = files[file_i];
    }
    arrfree(directories);
    arrfree(files);
  }
}
