#ifndef VOLE_TEXT_VIEW_H
#define VOLE_TEXT_VIEW_H

#include "directory.h"
#include "nav.h"

// ------------------------------------------------------------------------------------------------

#define TEXTVIEW_MAX_SIZE 65536  // 64 KiB

typedef struct {
  BufNav nav;
  char* title;
  char* text;
  char** lines;
} TextView;

typedef enum {
  kTextParsedOK,
  kTextParsedErr,
} TextParseResult;

// ------------------------------------------------------------------------------------------------

void FreeTextView(TextView* view);
void TextViewFromString(TextView* view, char* str, char* title);
TextParseResult TextViewFromFile(TextView* view, DirectoryElement* element);

#endif
