#ifndef VOLE_EVENTS_H
#define VOLE_EVENTS_H

#include "app.h"

// ------------------------------------------------------------------------------------------------

/// Poll for events and process them, updating AppState accordingly.
///
/// @param[in,out] state  The AppState to update.
void HandleEvents(AppState* state);

#endif
