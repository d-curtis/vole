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
  char* last_full_path;
} TextView;

typedef enum {
  kFileReadOK,
  kFileReadErr,
} FileReadResult;

// ------------------------------------------------------------------------------------------------

/// Safely free a previously used TextView
///
/// @param view   The TextView to free
void FreeTextView(TextView* view);

// ------------------------------------------------------------------------------------------------

/// Create a TextView from a given string
///
/// @param[out] view  Must be empty- zero-initialised, or cleared with FreeTextView
/// @param str        Heap string for the view's content. View takes ownership & modifies it.
/// @param title      String to be copied for the view's title
void TextViewFromString(TextView* view, char* str, char* title);

// ------------------------------------------------------------------------------------------------

/// Open & read a file, and use TextViewFromString to creae a TextView
///
/// @param[out] view  Pointer to where to populate with the view. Will be freed.
/// @param element    Pointer to the DirectoryElement representing the file to read.
FileReadResult TextViewFromFile(TextView* view, DirectoryElement* element);

// ------------------------------------------------------------------------------------------------

#endif
