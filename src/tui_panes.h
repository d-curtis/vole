#ifndef VOLE_TUI_PANES_H
#define VOLE_TUI_PANES_H

#include <stdbool.h>
#include <termbox2.h>
#include <widgets.h>

#include "app.h"
#include "command.h"
#include "directory.h"
#include "text_view.h"
#include "theme.h"

// ------------------------------------------------------------------------------------------------

/// Draw a Directory pane; This is a pane displaying a given DirectoryView as a navigable list
///
/// @param points   Bounding rectangle
/// @param view     The view data to render
/// @param focused  Whether this pane has focus
/// @param theme    Colour theme to use
void WidgetDirectoryPane(
    struct widget_points* points,
    DirectoryView* view,
    bool focused,
    Theme* theme
);

// ------------------------------------------------------------------------------------------------

/// Draw a Reader pane
///
/// @param points   Bounding rectangle
/// @param view     The view data to render
/// @param focused  Whether this pane has focus
/// @param theme    Colour theme to use
void WidgetReaderPane(struct widget_points* points, TextView* view, bool focused, Theme* theme);

// ------------------------------------------------------------------------------------------------

/// Draw the status line
///
/// @param vim_buf       The current action buffer
/// @param vim_state     Parse state for the current action buffer
/// @param search_buf    The current search buffer
/// @param mode          The current UI mode
/// @param search_valid  Whether the search buffer is valid
/// @param theme         Colour theme to use
void WidgetStatusLine(
    const char* vim_buf,
    VimActionState vim_state,
    const char* search_buf,
    ActiveMode mode,
    bool search_valid,
    Theme* theme
);

// ------------------------------------------------------------------------------------------------

/// Draw a Help reader pane
///
/// @param points  Bounding rectangle
/// @param theme   Colour theme to use
void WidgetHelpPane(struct widget_points* points, Theme* theme);

#endif
