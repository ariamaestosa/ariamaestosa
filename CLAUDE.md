# CLAUDE.md

Aria Maestosa is a MIDI sequencer and editor written in C++ with wxWidgets.

## Definition of done

**A code change is not complete until a unit test that covers it passes.**

- Add a new `UNIT_TEST` for the change, or extend an existing one, so that the changed behavior is exercised (see [Unit tests](#unit-tests)).
- Build with `scons config=debug -j$(nproc)` and run the whole suite with `echo 0 | ./Aria --utest`. Every test must print `passed`. There must be no `FAILED` lines, and the run must not abort partway through.
- Do not report a change as done, or commit it, while any test fails. If a test can't reasonably be written for a change, say so explicitly. Don't skip it silently.

## Building

Use the **system** `scons`. Do not use the bundled copy in `scons/` (`scons-local-1.3.0`). It needs Python 2 and no longer works.

```sh
scons config=debug -j$(nproc)     # debug build (what the VS Code build task runs)
scons -j$(nproc)                  # release build (the default config)
scons -c                          # clean
```

- The build writes the `Aria` executable to the repo root and puts each `.o` file next to its source.
- A debug build adds `-g -Wall -Wextra -Wfatal-errors -D_MORE_DEBUG_CHECKS -D_CHECK_FOR_LEAKS -DDEBUG=1`. Compilation stops at the first error.
- Other `scons` options: `renderer=[opengl|wxwidgets]` (on Linux the default is `wxwidgets`), `jack=1`, `WXCONFIG=/path/to/wx-config`, `CXXFLAGS=...`, `LDFLAGS=...`. Run `scons -h` for the full list.
- `SConstruct` compiles **every `*.cpp` under the repo root** (`RecursiveGlob(".", "*.cpp")`). Never leave stray or scratch `.cpp` files anywhere in the tree, because they will be compiled and linked in.
- Linux dependencies: wxWidgets (through `wx-config`), ALSA (`asound`), glib-2.0 (through `pkg-config`), and GL/GLU when building with the OpenGL renderer.

## Running and testing

```sh
./Aria             # run the app
./Aria --verbose   # turn on wx info/verbose logging
./Aria --utest     # open the interactive unit-test menu, then exit
```

## Unit tests

There is no separate test binary. Tests are compiled into `Aria` itself, and **only in debug builds**: `UNIT_TEST` registers a test only when `_MORE_DEBUG_CHECKS` is defined. On a release build, `--utest` prints "Unit tests were not compiled into this binary".

### Running

`./Aria --utest` prints a numbered tree of groups and tests, then reads one number from stdin. `0` runs everything. Groups are named after the source path, for example `Actions.AddNote` or `Midi.Note`. To run without the prompt, pipe the choice in:

```sh
scons config=debug -j$(nproc)
echo 0 | ./Aria --utest              # run all tests
echo 0 | ./Aria --utest | grep -v passed   # show only failures
echo -1 | ./Aria --utest             # print the menu only, to find the IDs ("Invalid input" is expected)
```

- Each test prints `passed` or `FAILED : <message>`, with ANSI colors. The process **always exits 0**, so check the output, not the exit code.
- The app is a wxWidgets GUI program, so `--utest` needs a display (`$DISPLAY` or Wayland). On a headless machine, wrap it in `xvfb-run`.
- An `ASSERT` failure inside app code (as opposed to a `require` failure) aborts the whole process and dumps core. Tests after that one do not run. If the output stops partway through, the last `Running test case ...` line is the culprit.
- The menu IDs depend on which tests exist, so they change when tests are added. Look them up again rather than hard-coding them.

### Writing

Write tests inline in the `.cpp` file they cover, usually at the bottom, using the macros in `Src/UnitTest.h`:

```cpp
#include "UnitTest.h"
#include "UnitTestUtils.h"   // TestSequenceProvider, if the code needs a current Sequence

namespace TestMyFeature      // keeps the test class name from clashing with others
{
    using namespace AriaMaestosa;

    UNIT_TEST( TestSomething )
    {
        require(condition, "description of what should hold");
        require_e(seq->getTrackAmount(), ==, 3, "track count after action");  // prints both values on failure
    }
}
```

- `UNIT_TEST( Name )` declares a class named `Name`. Names must be unique within their namespace, so wrap tests in a per-file namespace.
- `require` and `require_e` throw `std::logic_error`. The runner catches it, reports the failure and goes on to the next test.
- Code that needs a sequence builds one with `new Sequence(NULL, NULL, NULL, NULL, false)`, then calls `AriaMaestosa::setCurrentSequenceProvider(&provider)` with a `TestSequenceProvider`. See `Src/Actions/AddTrack.cpp` and `Src/Actions/AddNote.cpp`.
- There is nothing to register: any `.cpp` file is picked up automatically (see the glob note above). Rebuild in debug mode and the new test shows up in the menu.

## Layout

- `Src/`: the application source
  - `Actions/`: undoable edit operations. Each one derives from `SingleTrackAction`, `MultiTrackAction` or `EditAction` (all declared in `EditAction.h`).
  - `Editors/`: the track editors (keyboard, guitar, drum, score, controller)
  - `Midi/`: the sequence, track and note model, and the MIDI players in `Midi/Players/`
  - `GUI/`, `Dialogs/`, `Pickers/`: the wxWidgets UI
  - `Renderers/`: the OpenGL and wxWidgets drawing back ends
  - `Printing/`: score and tablature printing
  - `IO/`: file loading and saving
- `libjdkmidi/`, `rtmidi/`, `irrXML/`: bundled third-party libraries. Avoid changing them.
- `Resources/`: runtime data files (installed to `share/Aria`)
- `international/`: translations (`.po` and `.mo` files)
- `OSX/`, `win32/`, `Freedesktop/`: platform packaging
