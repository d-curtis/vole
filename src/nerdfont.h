#ifndef VOLE_NERDFONT_H
#define VOLE_NERDFONT_H

#include <stdint.h>

#include "directory.h"
#include "theme.h"

typedef struct {
  uint32_t glyph;   // Unicode code point, ready for tb_set_cell
  IconColor color;  // index into Theme.icon_colors
} FileIcon;

// ------------------------------------------------------------------------------------------------

/// Finds the icon for a directory entry. Files match on their whole name first,
/// then their extension. Only extensions ignore case.
///
/// @param name  Name of the entry, without its path.
/// @param type  Whether it is a file or a directory.
/// @return The matching icon, or a default one.
FileIcon LookupFileIcon(const char* name, DirectoryElementType type);

#endif
