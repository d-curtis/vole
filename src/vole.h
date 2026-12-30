#ifndef VOLE_H
#define VOLE_H

// ----- [ std headers ]
#include <ctype.h>
#include <dirent.h>
#include <grp.h>
#include <limits.h>
#include <locale.h>
#include <pwd.h>
#include <regex.h>
#include <stb_ds.h>
#include <stdio.h>

// ----- [ external headers ]
#include <termbox2.h>
#include <widgets.h>

// ----- [ local headers ]
#include "app.h"
#include "command.h"
#include "directory.h"
#include "events.h"
#include "nav.h"
#include "nerdfont.h"
#include "search.h"
#include "sort.h"
#include "text_view.h"
#include "theme_ayu_mirage.h"
#include "tui_helpers.h"
#include "tui_panes.h"

// ----- [ macros ]
#define MIN(a, b) ((a < b) ? a : b)
#define MAX(a, b) ((a > b) ? a : b)

#endif
