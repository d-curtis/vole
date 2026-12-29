#include "vole.h"

static int SortAlphabetical(const void *a, const void *b) {
  const DirectoryElement *e1 = a;
  const DirectoryElement *e2 = b;
  return strcmp(e1->element_name, e2->element_name);
}

static int SortExtension(const void *a, const void *b) { return 0; }
static int SortModified(const void *a, const void *b) { return 0; }
static int SortSize(const void *a, const void *b) { return 0; }

void SortDirectoryView(DirectoryView *view) {
  void *compare_func = 0;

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

  qsort(view->elements, arrlen(view->elements), sizeof(DirectoryElement),
        compare_func);
}
