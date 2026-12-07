# Third-party notices

TRG Launcher is licensed under the GNU General Public License version 3 (see [LICENSE](LICENSE)). The parts below
come from other projects and keep their own licences, which allow them to be part of a GPL program.

## In this repository

### Trials HD Recompiled: STFS package reader

`launcher2/src/stfs_package.cpp` and `launcher2/src/stfs_package.h` are from
[Trials HD Recompiled](https://github.com/snufflyyy/trials-hd-recompiled) by snufflyyy (`src/installer/`), with
changes.

```
MIT License

Copyright (c) 2026 snufflyyy

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### Noto Sans

The fonts in `launcher2/linux/fonts` are under the SIL Open Font License 1.1: see
[launcher2/linux/fonts/OFL.txt](launcher2/linux/fonts/OFL.txt).

## Downloaded when building

CMake fetches these; a program built from this repository includes them, so ship their notices with it.

| Project | Licence |
| --- | --- |
| [Dear ImGui](https://github.com/ocornut/imgui) | MIT |
| [SDL2](https://github.com/libsdl-org/SDL) | zlib |
| [stb](https://github.com/nothings/stb) | MIT or public domain (the choice is yours) |
