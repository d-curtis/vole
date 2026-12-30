// Ayu Mirage as it looks in Neovim with https://github.com/Shatur/neovim-ayu
// (e5a9f0f). The trailing comments name the matching Neovim highlight group, or
// the plugin's palette colour where no group fits.
#ifndef THEME_AYU_MIRAGE_H
#define THEME_AYU_MIRAGE_H

#include "theme.h"

static const Theme kThemeAyuMirage = {
    .background_sunken = 0x161922,  // TabLine
    .background_popup = 0x1f2430,   // NormalFloat
    .background = 0x1f2430,         // Normal
    .background_raised = 0x242936,  // not in Neovim: upstream ayu's surface.lift
    .background_panel = 0x1c212b,   // StatusLine, Folded

    .text = 0xcccac2,        // Normal
    .text_muted = 0x707a8c,  // StatusLineNC
    .text_faint = 0x4a505a,  // palette gutter_normal

    .border = 0x6c7a8b,        // FloatBorder
    .guide = 0x323843,         // LineNr, NonText
    .guide_active = 0x444a55,  // palette guide_active

    .selection_background = 0x23344b,           // Visual
    .selection_background_inactive = 0x171b24,  // CursorLine
    .selection_background_subtle = 0x171b24,    // CursorLine

    .match_text = 0x1f2430,                // Search, CurSearch
    .match_background_current = 0xffdfb3,  // CurSearch
    .match_background = 0xdfbfff,          // Search

    .accent = 0xffcc66,          // CursorLineNr
    .text_on_accent = 0x1f2430,  // lualine visual mode
    .error = 0xff6666,           // ErrorMsg

    .vcs_added = 0x87d96c,     // Added
    .vcs_modified = 0x80bfff,  // Changed
    .vcs_removed = 0xf27983,   // Removed

    .file = 0xcccac2,        // Normal
    .directory = 0xffd173,   // Directory
    .symlink = 0x95e6cb,     // palette regexp
    .executable = 0xd5ff80,  // palette string
    .icon_colors =
        {
            [kIconAzure] = 0x5ccfe6,   // MiniIconsAzure
            [kIconBlue] = 0x73d0ff,    // MiniIconsBlue
            [kIconCyan] = 0x95e6cb,    // MiniIconsCyan
            [kIconGreen] = 0xd5ff80,   // MiniIconsGreen
            [kIconGrey] = 0xcccac2,    // MiniIconsGrey
            [kIconOrange] = 0xffad66,  // MiniIconsOrange
            [kIconPurple] = 0xd3b8f9,  // MiniIconsPurple
            [kIconRed] = 0xff6666,     // MiniIconsRed
            [kIconYellow] = 0xffdfb3,  // MiniIconsYellow
        },

    .status_text = 0xcccac2,        // lualine section c
    .status_background = 0x101521,  // lualine section c
};

#endif
