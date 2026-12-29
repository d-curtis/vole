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

  if (view->sort_flags & kSortFlagReverse) {
    for (int i = 0, j = n - 1; i < j; i++, j--) {
      DirectoryElement tmp = view->elements[i];
      view->elements[i] = view->elements[j];
      view->elements[j] = tmp;
    }
  }
}
