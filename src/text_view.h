#ifndef VOLE_TEXT_VIEW_H
#define VOLE_TEXT_VIEW_H

#include <errno.h>

#include "directory.h"
#include "nav.h"

// ------------------------------------------------------------------------------------------------

#define TEXTVIEW_MAX_SIZE 65536  // 64 KiB

typedef struct {
  BufNav nav;
  char* title;
  char* text;
  char** lines;
  errno_t err;
} TextView;

typedef enum {
  kFileReadOK,
  kFileReadErr,
} FileReadResult;

// ------------------------------------------------------------------------------------------------

void FreeTextView(TextView* view);
void TextViewFromString(TextView* view, char* str, char* title);
FileReadResult TextViewFromFile(TextView* view, DirectoryElement* element);

#endif
