#include <assert.h>
#include <stdio.h>

#include "dcfm.h"

void TestVimGrammar() {
  VimAction action = {0};

  // Test for empty string
  assert(ParseVimGrammar("", &action) == kActionParseNone);
  puts("Empty string OK");

  // Test for single motions
  ParseVimGrammar("j", &action);
  assert(action.motion_type == kMotionLineDown);
  ParseVimGrammar("k", &action);
  assert(action.motion_type == kMotionLineUp);
  ParseVimGrammar("G", &action);
  assert(action.motion_type == kMotionLastLine);
  puts("Single motions OK");

  // Invalid (not in LUT)
  VimActionState result = ParseVimGrammar("x", &action);
  assert(action.motion_type == kMotionNone);
  assert(result == kActionParseInvalid);
  puts("Invalid motion OK");
}

int main(void) {
  puts("===== Test Vim Grammar =====");
  TestVimGrammar();
  puts("=====  All tests OK!   =====");
}
