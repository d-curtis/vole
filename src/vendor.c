// Single-header libraries keep their function bodies behind a macro.
// Exactly one .c file defines it; everyone else just includes the header.
#define TB_IMPL
#include <termbox2.h>

#define STB_DS_IMPLEMENTATION
#include <stb_ds.h>
