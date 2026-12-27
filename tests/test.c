#include <assert.h>
#include <stdio.h>

#include "vole.h"

void TestVimGrammar() {
  VimAction action = {0};
  VimActionState result;

  // Test for empty string
  assert(ParseVimGrammar("", &action) == kActionParseNone);
  puts("[OK] Empty string");

  // Test for single motions
  ParseVimGrammar("j", &action);
  assert(action.motion_type == kMotionLineDown);
  ParseVimGrammar("k", &action);
  assert(action.motion_type == kMotionLineUp);
  ParseVimGrammar("G", &action);
  assert(action.motion_type == kMotionNamedLine);
  puts("[OK] Single motions");

  // Invalid (not in LUT)
  result = ParseVimGrammar("x", &action);
  assert(action.motion_type == kMotionNone);
  assert(result == kActionParseInvalid);
  puts("[OK] Invalid motion");

  // Partial match
  result = ParseVimGrammar("g", &action);
  assert(action.motion_type == kMotionNone);
  assert(result == kActionParsePending);

  // Invalid (confirm partial strncmp is the right way round)
  result = ParseVimGrammar("ggg", &action);
  assert(action.motion_type == kMotionNone);
  assert(result == kActionParseInvalid);
  puts("[OK] Partial motion");

  // Valid multi-token match
  result = ParseVimGrammar("gg", &action);
  assert(action.motion_type == kMotionFirstLine);
  assert(result == kActionParseComplete);
  puts("[OK] Multi-token motion");

  // Leading numbers are ignored
  result = ParseVimGrammar("123gg", &action);
  assert(action.motion_type == kMotionFirstLine);
  assert(result == kActionParseComplete);
  puts("[OK] Leading numbers");

  // Start testing counts
  result = ParseVimGrammar("j", &action);
  assert(result == kActionParseComplete);
  assert(action.motion_count == 0);
  assert(action.motion_type == kMotionLineDown);
  puts("[OK] j -> complete / 0 / down");

  result = ParseVimGrammar("5", &action);
  assert(result == kActionParsePending);
  assert(action.motion_count == 5);
  assert(action.motion_type == kMotionNone);
  puts("[OK] 5 -> pending / 5 / none");

  result = ParseVimGrammar("5j", &action);
  assert(result == kActionParseComplete);
  assert(action.motion_count == 5);
  assert(action.motion_type == kMotionLineDown);
  puts("[OK] 5j -> complete / 5 / down");

  result = ParseVimGrammar("10j", &action);
  assert(result == kActionParseComplete);
  assert(action.motion_count == 10);
  assert(action.motion_type == kMotionLineDown);
  puts("[OK] 10j -> complete / 10 / down");

  result = ParseVimGrammar("12gg", &action);
  assert(result == kActionParseComplete);
  assert(action.motion_count == 12);
  assert(action.motion_type == kMotionFirstLine);
  puts("[OK] 12gg -> complete / 12 / first line");

  result = ParseVimGrammar("5g", &action);
  assert(result == kActionParsePending);
  assert(action.motion_count == 5);
  assert(action.motion_type == kMotionNone);
  puts("[OK] 5g -> pending / 5 / none");

  result = ParseVimGrammar("0j", &action);
  assert(result == kActionParseInvalid);
  puts("[OK] 0j -> invalid");

  result = ParseVimGrammar("5x", &action);
  assert(result == kActionParseInvalid);
  puts("[OK] 5x -> invalid");
}

void TestFileIcons() {
  FileIcon c = LookupFileIcon("main.c", kFile);
  assert(c.glyph == 0xF0671 && c.color == kIconBlue);
  assert(LookupFileIcon("photo.PNG", kFile).glyph == 0xF0E2D);
  assert(LookupFileIcon("Makefile", kFile).glyph == 0xF1064);
  puts("[OK] Known files");

  FileIcon unknown = LookupFileIcon("noext", kFile);
  assert(unknown.glyph == 0xF0214 && unknown.color == kIconGrey);
  assert(LookupFileIcon("x.", kFile).glyph == unknown.glyph);
  assert(LookupFileIcon("x.zzz", kFile).glyph == unknown.glyph);
  puts("[OK] Unknown files -> default");

  assert(LookupFileIcon("src", kDirectory).glyph == 0xF0D09);
  assert(LookupFileIcon("main.c", kDirectory).glyph == 0xF024B);
  puts("[OK] Directories");
}

int main(void) {
  puts("===== Test Vim Grammar =====");
  TestVimGrammar();
  puts("===== Test File Icons =====");
  TestFileIcons();
  puts("=====  All tests OK!   =====");
}
