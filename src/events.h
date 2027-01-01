#ifndef VOLE_EVENTS_H
#define VOLE_EVENTS_H

#include "app.h"

// ------------------------------------------------------------------------------------------------

/// Populate AppState with the results of the current search buffer
///
/// @param[in, out] state   The AppState to update.
void ApplySearch(AppState* state);

// ------------------------------------------------------------------------------------------------

/// Update AppState's file preview TextView with the currently selected DirectoryElement
///
/// @param[in, out] state   The AppState to update.
void ApplyFilePreview(AppState* state);

/// Dispatch a VimCommand into its implementation
///
/// @param[in, out] state   The current AppState
/// @param command          The vim command to attempt (2j, 12G, ex.)
void ApplyVimCommand(AppState* state, const VimCommand* command);

// ------------------------------------------------------------------------------------------------

/// Poll for events and process them, updating AppState accordingly.
///
/// @param[in,out] state    The AppState to update.
void HandleEvents(AppState* state);

// ------------------------------------------------------------------------------------------------

#endif
