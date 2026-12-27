# vole

Like its quick and scrappy namesake, this app burrows through directories as a project to practice and play around with C.
Fairly strongly inspired by the much more complete and professional [vifm](https://github.com/vifm/vifm)


## Status

Very much not worth trying yet


## Vendored libraries

- [termbox2](https://github.com/termbox/termbox2) v2.7.0: terminal UI
- [stb_ds](https://github.com/nothings/stb/blob/master/stb_ds.h) v0.98: growable arrays and hash maps
- [termbox-widgets](https://github.com/git-bruh/termbox-widgets) commit 8907de1: input field and tree widgets

## Debugging

Builds include UndefinedBehaviorSanitizer, which reports bugs such as integer overflow on
stderr. The UI would garble those reports, so run `./build/vl 2>err.log` and read the file.
If a crash leaves the terminal in a mess, type `reset`.

To look for memory leaks on macOS: `leaks --atExit -- ./build/test`.

AddressSanitizer, which catches most other memory bugs, is off because Apple clang 17's
version hangs on macOS 27. After an Xcode update, try
`make clean test SAN=-fsanitize=address,undefined`.

