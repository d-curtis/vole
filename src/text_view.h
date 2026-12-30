#ifndef VOLE_TEXT_VIEW_H
#define VOLE_TEXT_VIEW_H

#include "nav.h"

typedef struct {
  BufNav nav;
  char* title;
  char* text;
  char** lines;
} TextView;

#endif
