#include "vole.h"

// ------------------------------------------------------------------------------------------------

typedef struct {
  const char* key_code;
  VimCommandType command_type;
} VimCommandBinding;

static const VimCommandBinding kCommandBindings[] = {
    {"j", kCommandLineDown},
    {"k", kCommandLineUp},
    {"G", kCommandNamedLine},
    {"gg", kCommandFirstLine},
    {"l", kCommandMoveRight},
    {"h", kCommandMoveLeft},
    {"n", kCommandNextSearch},
    {"N", kCommandPrevSearch},
    {"sn", kCommandSortName},
    {"sm", kCommandSortModified},
    {"ss", kCommandSortSize},
    {"se", kCommandSortExtension},
    {"sr", kCommandSortToggleReverse},
    {"sd", kCommandSortToggleDirectoriesFirst}
};

static const size_t kCommandBindingCount = sizeof kCommandBindings / sizeof kCommandBindings[0];

// ------------------------------------------------------------------------------------------------

/// Crawl through a command attempting to match it to a `VimCommandType` through
/// the `VimCommandBinding` table.
///
/// @param command_str        The string to match with
/// @param[out] command_type  The result to populate
/// @retval kActionParseNone      Empty string
/// @retval kActionParsePending   command_str is partial match on >=1 entry in the LUT
/// @retval kActionParseComplete  command_str is a complete match
/// @retval kActionParseInvalid   command_str does not match any known entries in the LUT
static VimActionState LookupCommandBinding(const char* command_str, VimCommandType* command_type) {
  // Reset
  *command_type = kCommandNone;

  // Empty string
  if (command_str[0] == '\0') {
    return kActionParseNone;
  }

  // Complete match?
  for (size_t i = 0; i < kCommandBindingCount; i++) {
    if (strcmp(kCommandBindings[i].key_code, command_str) == 0) {
      *command_type = kCommandBindings[i].command_type;
      return kActionParseComplete;
    }
  }

  // Partial match?
  for (size_t i = 0; i < kCommandBindingCount; i++) {
    if (strncmp(kCommandBindings[i].key_code, command_str, strlen(command_str)) == 0) {
      return kActionParsePending;
    }
  }

  return kActionParseInvalid;
}

// ------------------------------------------------------------------------------------------------

VimActionState ParseVimGrammar(const char* vim_buf, VimCommand* command) {
  if (vim_buf[0] == '0') {
    return kActionParseInvalid;
  }
  const char* command_buf = vim_buf;

  // Dance over any leading digits
  command->count = 0;
  while (isdigit(*command_buf)) {
    command->count = MIN(command->count * 10 + (*command_buf - '0'), 99999);
    command_buf++;
  }

  VimActionState command_parse = LookupCommandBinding(command_buf, &command->type);

  if (command_parse == kActionParseNone && (command_buf != vim_buf)) {
    // No command yet, but we did read a count, so override as pending and wait
    // for more
    command_parse = kActionParsePending;
  }

  return command_parse;
}
