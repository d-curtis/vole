// The colours every theme must provide, named by use.
// Values are 0xRRGGBB and need tb_set_output_mode(TB_OUTPUT_TRUECOLOR).
// termbox2 reads 0 as "terminal default", so use TB_HI_BLACK for pure black.
#ifndef THEME_H
#define THEME_H

#include <stdint.h>

// The colours icons can have, as indexes into Theme.icon_colors
typedef enum {
  kIconAzure,
  kIconBlue,
  kIconCyan,
  kIconGreen,
  kIconGrey,
  kIconOrange,
  kIconPurple,
  kIconRed,
  kIconYellow,
  kIconColorCount,  // not a colour: keep last
} IconColor;

typedef struct {
  // Background layers
  uint32_t background_sunken;
  uint32_t background_popup;
  uint32_t background;
  uint32_t background_raised;
  uint32_t background_panel;

  // Text, from most to least prominent
  uint32_t text;
  uint32_t text_muted;
  uint32_t text_faint;

  // Lines
  uint32_t border;
  uint32_t guide;
  uint32_t guide_active;

  // Selected row: strong, unfocused, and a subtle alternative
  uint32_t selection_background;
  uint32_t selection_background_inactive;
  uint32_t selection_background_subtle;

  // Search matches
  uint32_t match_text;
  uint32_t match_background_current;
  uint32_t match_background;

  // Emphasis and state
  uint32_t accent;
  uint32_t text_on_accent;
  uint32_t error;

  // Version control
  uint32_t vcs_added;
  uint32_t vcs_modified;
  uint32_t vcs_removed;

  // Directory entries
  uint32_t file;
  uint32_t directory;
  uint32_t symlink;
  uint32_t executable;
  uint32_t icon_colors[kIconColorCount];

  // Status line
  uint32_t status_text;
  uint32_t status_background;
} Theme;

#endif
