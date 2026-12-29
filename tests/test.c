#include <assert.h>
#include <stdio.h>

#include "vole.h"

void TestVimGrammar() {
  VimCommand command = {0};
  VimActionState result;

  // Test for empty string
  assert(ParseVimGrammar("", &command) == kActionParseNone);
  puts("[OK] Empty string");

  // Test for single motions
  ParseVimGrammar("j", &command);
  assert(command.type == kCommandLineDown);
  ParseVimGrammar("k", &command);
  assert(command.type == kCommandLineUp);
  ParseVimGrammar("G", &command);
  assert(command.type == kCommandNamedLine);
  puts("[OK] Single motions");

  // Invalid (not in LUT)
  result = ParseVimGrammar("x", &command);
  assert(command.type == kCommandNone);
  assert(result == kActionParseInvalid);
  puts("[OK] Invalid motion");

  // Partial match
  result = ParseVimGrammar("g", &command);
  assert(command.type == kCommandNone);
  assert(result == kActionParsePending);

  // Invalid (confirm partial strncmp is the right way round)
  result = ParseVimGrammar("ggg", &command);
  assert(command.type == kCommandNone);
  assert(result == kActionParseInvalid);
  puts("[OK] Partial motion");

  // Valid multi-token match
  result = ParseVimGrammar("gg", &command);
  assert(command.type == kCommandFirstLine);
  assert(result == kActionParseComplete);
  puts("[OK] Multi-token motion");

  // Leading numbers are ignored
  result = ParseVimGrammar("123gg", &command);
  assert(command.type == kCommandFirstLine);
  assert(result == kActionParseComplete);
  puts("[OK] Leading numbers");

  // Start testing counts
  result = ParseVimGrammar("j", &command);
  assert(result == kActionParseComplete);
  assert(command.count == 0);
  assert(command.type == kCommandLineDown);
  puts("[OK] j -> complete / 0 / down");

  result = ParseVimGrammar("5", &command);
  assert(result == kActionParsePending);
  assert(command.count == 5);
  assert(command.type == kCommandNone);
  puts("[OK] 5 -> pending / 5 / none");

  result = ParseVimGrammar("5j", &command);
  assert(result == kActionParseComplete);
  assert(command.count == 5);
  assert(command.type == kCommandLineDown);
  puts("[OK] 5j -> complete / 5 / down");

  result = ParseVimGrammar("10j", &command);
  assert(result == kActionParseComplete);
  assert(command.count == 10);
  assert(command.type == kCommandLineDown);
  puts("[OK] 10j -> complete / 10 / down");

  result = ParseVimGrammar("12gg", &command);
  assert(result == kActionParseComplete);
  assert(command.count == 12);
  assert(command.type == kCommandFirstLine);
  puts("[OK] 12gg -> complete / 12 / first line");

  result = ParseVimGrammar("5g", &command);
  assert(result == kActionParsePending);
  assert(command.count == 5);
  assert(command.type == kCommandNone);
  puts("[OK] 5g -> pending / 5 / none");

  result = ParseVimGrammar("0j", &command);
  assert(result == kActionParseInvalid);
  puts("[OK] 0j -> invalid");

  result = ParseVimGrammar("5x", &command);
  assert(result == kActionParseInvalid);
  puts("[OK] 5x -> invalid");

  // Sort commands share the "s" prefix
  result = ParseVimGrammar("s", &command);
  assert(result == kActionParsePending);
  assert(command.type == kCommandNone);
  result = ParseVimGrammar("sn", &command);
  assert(result == kActionParseComplete);
  assert(command.type == kCommandSortName);
  result = ParseVimGrammar("sx", &command);
  assert(result == kActionParseInvalid);
  puts("[OK] s -> pending, sn -> sort by name, sx -> invalid");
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
