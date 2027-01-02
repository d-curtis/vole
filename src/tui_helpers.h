#ifndef VOLE_TUI_HELPERS_H
#define VOLE_TUI_HELPERS_H

#include <stddef.h>
#include <sys/types.h>
#include <termbox2.h>
#include <widgets.h>

#include "directory.h"
#include "theme.h"

typedef enum { kTruncateLeft, kTruncateRight } TruncateSide;

// ------------------------------------------------------------------------------------------------

/// Prints a string, shortening it with "…" if it doesn't fit.
///
/// @param x      Column of the first character.
/// @param y      Row to print on.
/// @param max_x  Column to stop before (exclusive).
/// @param fg     Text colour.
/// @param bg     Background colour.
/// @param str    The string to print.
/// @param side   Which end of the string to cut off.
/// @return The number of columns drawn.
int PrintTruncated(
    int x,
    int y,
    int max_x,
    uintattr_t fg,
    uintattr_t bg,
    const char* str,
    TruncateSide side
);

// ------------------------------------------------------------------------------------------------

/// Return the number of digits in a number. 100 -> 3
///
/// @param n  Number to count
/// @return How many digits are in n
int CountDigits(int n);

// ------------------------------------------------------------------------------------------------

/// Translate a byte size into more readable units
///
/// @param byte_size  Input size in bytes
/// @param[out] buf   Buffer to use for output
/// @param buf_len    Length of the output buffer
void HumanReadableSize(off_t byte_size, char* buf, size_t buf_len);

// ------------------------------------------------------------------------------------------------

/// Look up a shorthand string for a given SortType
///
/// @param[out] buf    Buffer to use for output
/// @param sort_type   Enum to look up a string for
/// @param sort_flags  Flags to add to the string
/// @return Number of columns the result string takes up
int SortTypeToString(char* buf, SortType sort_type, SortFlags sort_flags);

// ------------------------------------------------------------------------------------------------

/// Adjust the overall brightness of the current display buffer
///
/// @param area     Bounding rectangle to apply
/// @param percent  Percentage of output lightness
void SetBrightness(struct widget_points* area, int percent);

// ------------------------------------------------------------------------------------------------

/// Draw text flanked by box drawing characters, to style with pane borders.
///
/// @param text     The string to draw
/// @param start_x  Starting X position
/// @param end_x    Maximum X position, to truncate to
/// @param y        Y position
/// @param theme    Theme to use for colours
void DrawBorderText(const char* text, int start_x, int end_x, int y, Theme* theme);

// ------------------------------------------------------------------------------------------------

/// Draw a DirectoryElement row
///
/// @param view         The view the element lives in
/// @param element_idx  Index of the element in the view
/// @param start_x      Starting X position
/// @param end_x        Ending X position
/// @param y            Y position
/// @param focused      If pane has focus, don't draw the row highlight
/// @param theme        Theme to use for colours
void DrawDirectoryElementRow(
    DirectoryView* view,
    int element_idx,
    int start_x,
    int end_x,
    int y,
    Theme* theme
);

#endif
