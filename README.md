# FlintAutoClicker

A Windows and macOS autoclicker and macro recorder with a clean, customizable interface.

[Download for Windows](https://github.com/AtharvaMore1/Flint-Autoclicker/releases/latest/download/FlintAutoClicker.exe)

[Download for Mac](https://github.com/AtharvaMore1/Flint-Autoclicker/releases/latest/download/FlintAutoClicker.dmg)

## Features

### Autoclicker

- Mouse clicks or custom keyboard input.
- Adjustable intervals and random timing offsets.
- Continuous clicking or a set click count.
- Fixed click locations with a screen picker.
- Toggle or hold-to-click hotkeys.

### Macros

- Record and replay mouse buttons, keyboard inputs, and scrolling.
- Build and edit sequences with clicks, key presses, holds, scrolls, and waits.
- Continuous playback or a set number of loops.
- Adjustable playback speed and pauses between loops.
- Save/load macros, multi-select editing, and undo/redo.

### Interface

- Light and dark themes.
- Save settings and macro drafts.

Interface icons by [Phosphor Icons](https://phosphoricons.com/), used under the MIT license.

<details>
<summary>Phosphor Icons license</summary>

MIT License

Copyright (c) 2023 Phosphor Icons

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

</details>

### Mouse movement recording

Enable **Record mouse movements** before pressing Record or F8. It starts off each time Flint opens. Clicks and scrolling still use their recorded positions when it is off. This setting affects new recordings only.

Flint samples changing screen coordinates about every 33 ms and keeps the final point before other inputs or stopping. Each **Move pointer** step includes its own delay. Double-click a step to edit its coordinates or delay. Use F8 or F10 to stop without recording the path back to the Stop button. Older Flint versions cannot open macros containing these new steps.

## macOS

Open the DMG, drag FlintAutoClicker into Applications, and open the installed copy. The preview uses an ad-hoc signature and has no Apple notarization. Use **Access** to review Accessibility (clicking and playback) and Input Monitoring (recording). Restart Flint if macOS requests it. A rebuilt app may require renewed permissions.

Use Fn with F6 or F8–F10 if the function row controls media. **Play Control as Command** changes playback for all Control keys, including standalone holds. It leaves saved steps unchanged. Key mapping uses US physical positions. Check screen coordinates before playing a Windows recording on another display. Avoid typing sensitive information while recording because Flint saves the current macro locally.

### Build locally

Install CMake, the Apple command line tools and Qt 6 with Quick. With Homebrew:

```sh
brew install qt cmake
cmake -S . -B build/mac -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix)"
cmake --build build/mac --parallel 4
ctest --test-dir build/mac --output-on-failure
bash tools/package-mac.sh
```

Homebrew builds for the host architecture. The Actions workflow requests both arm64 and x86_64 from a universal Qt kit. Ordinary pushes produce test artifacts. A main-branch commit titled exactly `Release v0.5.0` (with the desired version) creates the tag and publishes both downloads after testing. Version tags such as v0.5.0 publish one release containing the EXE and DMG after both jobs pass. A tag like v0.5.0-beta.1 publishes a prerelease.
