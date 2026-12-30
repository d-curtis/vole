#ifndef VOLE_COMMAND_H
#define VOLE_COMMAND_H

typedef enum {
  kActionParseNone,
  kActionParsePending,
  kActionParseComplete,
  kActionParseInvalid
} VimActionState;

typedef enum {
  kCommandNone,
  kCommandLineUp,
  kCommandLineDown,
  kCommandFirstLine,
  kCommandNamedLine,
  kCommandMoveRight,
  kCommandMoveLeft,
  kCommandNextSearch,
  kCommandPrevSearch,
  kCommandSortName,
  kCommandSortModified,
  kCommandSortSize,
  kCommandSortExtension,
  kCommandSortToggleReverse,
  kCommandSortToggleDirectoriesFirst,
} VimCommandType;

typedef struct {
  int count;  // 0 if not given
  VimCommandType type;
} VimCommand;

// ------------------------------------------------------------------------------------------------

/// Attempt to match an in-progress vim command, such as "5j", "gg", or "sn"
///
/// Grammar:
/// @code
/// command = [count] keys
/// count   = a digit 1-9, then optionally any other digits 0-9
/// keys    = any key_code in kCommandBindings: "j" | "gg" | "sn" | etc.
/// @endcode
///
/// Notes:
/// - Reads left to right, starts from the beginning on every call.
/// - A missing count is 0.
/// - Commands with no use for a count ignore it: "5sn" is the same as "sn".
///
/// @param vim_buf       The buffer containing an in-progress command
/// @param[out] command  A struct to populate
/// @retval kActionParseNone      The buffer is empty.
/// @retval kActionParsePending   Valid so far, but needs more keys
/// @retval kActionParseComplete  A complete match
/// @retval kActionParseInvalid   Can never become a valid command: "gx"
VimActionState ParseVimGrammar(const char* vim_buf, VimCommand* command);

#endif
