# AGENTS.md: Calculator

## Architecture Overview

This is a **Qt6/C++23 desktop calculator** (Linux, Qt Widgets) that looks and works like the calculator of Windows 10 and 11. The app is called **Calculator** wherever a user sees its name; `qt-calc` is the program and `io.github.wheat32.QtCalc` the app ID.

```
MainWindow (header, QStackedWidget, NavigationPane, SidePanel)
  ├── pages/    one CalcPage per kind of mode (calculator, programmer, converter, graphing, ...)
  │     └── widgets/   keypad, display, flyouts, graph, bits
  ├── engine/   what the keys do: entry, operators, memory, undo (no widgets)
  │     └── math/      numbers, functions, expressions, units, statistics (no widgets)
  ├── platform/ + ThemeManager   accent color, light or dark, keep on top
  └── update/   finds and installs new versions
```

**Key rules:**
- Everything without a window is compiled into the `calc_logic` library, which the app and the tests share. `engine/` and `math/` never include a widget.
- A page never calculates: it passes keys to its engine and shows what the engine says.
- Numbers are always `Number` (GNU MPFR, 512 bits), never `double`, except where something is drawn (`math/graphMath.h`).
- Functions that can fail return `std::expected<T, QString>` with the translated error that the display shows.

## Build & Run

```bash
# Configure (from src/)
cmake -B cmake-build-debug -DCMAKE_BUILD_TYPE=Debug
# Build
cmake --build cmake-build-debug
# Run
./cmake-build-debug/qt-calc
# Run all tests
cd cmake-build-debug && ctest --output-on-failure
```

`./build-appimage.sh` and `./build-flatpak.sh` build the packages into `dist/`.

## Key Files

| File | Purpose |
|---|---|
| `appMode.h`, `modeInfo.h` | The modes, their order in the menu, their names and icons |
| `appConfig.h/cpp` | Preferences → `~/.config/QtCalc/app.json` |
| `localization.h/cpp` | The app's languages, picking the system's one at the first start, and changing it while the app runs |
| `historyStore.h/cpp` | History, of the calculations and of the graphed equations → `$XDG_DATA_HOME/QtCalc/history.json` |
| `math/number.h`, `math/numberFormat.h` | The number type, and how numbers are shown and read |
| `math/expression.h` | Parser and evaluator for typed calculations (Expression, Graphing) |
| `math/graphMath.h`, `math/contour.h` | What a graph is made of: `graphMath` reads equations and inequalities and samples functions of x, `contour` follows every other equation through a grid |
| `math/region.h`, `math/keyPoints.h` | The area of an inequality, and a graph's zeros, intersections, highest and lowest points |
| `math/graphParameter.h`, `widgets/parameterRow.h` | A letter in an equation, as the a in `y = ax^2`, and its slider |
| `engine/infixEngine.h` | Operators with precedence, parentheses, repeated `=` and undo; shared by the calculator and programmer engines |
| `pages/calcPage.h` | What the window needs to know about a page (keys, history, memory, undo, and its `state()`) |
| `keyboardInput.h` | What a pressed key means, whatever the keyboard layout. Pages compare `KeyboardInput::key(event)` and never `event->key()` for what types a character |
| `widgets/numpadPoint.h` | Every text field for numbers needs one: the numpad's decimal key then types the user's decimal point, whatever the keyboard layout says |
| `widgets/calcButton.h` | Every key. Its label is markup: `x^{2}`, `log_{y}x`, or `@name` for an icon |
| `themeManager.h/cpp`, `style.qss` | The colors (`ThemeColors`) and the stylesheet, where `@name` stands for one of them |
| `platform/desktopAppearance.h` | The desktop's accent color and style: the XDG settings portal first, then `kdeglobals` and `gsettings`; changes apply while the app runs |
| `platform/packageUtils.h` | Whether this is the AppImage, the Flatpak or a native build, and what differs |
| `releaseFeed.h`, `releaseVersion.h` | Which GitHub release is an update, and which of its files is the AppImage |
| `update/updater.h`, `update/appImageReplacer.h` | The update: download beside the AppImage, compare the SHA-256 from GitHub, rename over the old file |
| `install.sh` | The installer that the README's commands run: finds the distro, installs FUSE if needed, then the AppImage (or the Flatpak on systems that are too old) and the start menu entry |

## Conventions

- **C++23**, strict conformance (`-extensions OFF`), `#pragma once` everywhere
- **No `.ui` files**: all layouts built programmatically in constructors
- **Singletons** via `static T& instance()`: `AppConfig`, `HistoryStore`, `Localization`, `ThemeManager`, `Updater`
- **Logging**: use `DBG_APP(msg)`, `DBG_SETTINGS(msg)`, `DBG_THEME(msg)`, `DBG_UPDATE(msg)` macros (stdout, tagged+timestamped). Never use `qDebug()`. The start prints the system (`logStart()` in `main.cpp`) and every setting (`AppConfig::logLoadedConfig()`, where a new setting belongs too), and `AppConfig` prints every setting that changes.
- **Qt's own messages** go to the systemd journal instead of the terminal when the output is not a terminal, on distros that build Qt that way (Arch): set `QT_FORCE_STDERR_LOGGING=1` when a script looks for them. `quietQt()` in `main.cpp` turns off the ones about things that are as they should be.
- **Look**: plain. Gray surfaces and one accent color, which is the desktop's, or a gray when it has none. Never write a color into a widget: take it from `ThemeColors`.
- **Icons**: [Bootstrap Icons](https://icons.getbootstrap.com) in `src/assets/`, under their own names, drawn in the text color by `svgIcon.h`. Draw one only when Bootstrap has none that fits. Operators and functions on keys are text. The app icon (`io.github.wheat32.QtCalc.svg`) is the project's own; after changing it, renew `appimage/io.github.wheat32.QtCalc.png` (see `build-appimage.sh`).
- **Versioning**: single source of truth is `src/version.json` (keys: `app_version`, `prerelease_version`). `prerelease_version` is empty for a normal release; set (letters, digits, dots and hyphens, e.g. `beta.1`) it makes the build a pre-release whose full version is `1.1.0-beta.1`. It is read at runtime only through `AppVersion::embedded()`, by CMake for the generated AppStream metainfo, and by the release workflow, so never hardcode a version or date anywhere else.
- **Releases**: the first push to `main` with a new full version builds and publishes a release tagged `v<full version>`; a non-empty `prerelease_version` makes it a GitHub pre-release that is not marked latest. Someone on a normal release is only offered normal releases, someone on a pre-release is offered anything newer.
- **Names of the released files** have no version in them (`qt-calc-x86_64.AppImage`): `install.sh`, the README and the updater of every installed copy look for them. Never rename them.
- **Testing an update**: build an AppImage with `CMAKE_ARGS=-DUPDATE_FEED_URL=http://127.0.0.1:8000/releases.json ./build-appimage.sh`, and serve a file there like the one of GitHub's releases API, with a newer AppImage.
- **Translations**: Qt Linguist. `i18n/qt_calc_en.ts` is the English template of every string the app shows (adding a language: `CONTRIBUTING.md`); when UI strings change, run the `update_translations` target so it stays complete, and translate the new strings in the other files. `Localization` loads the app's translation, and Qt's own in the same language.
  - When the language changes, `MainWindow` deletes everything in the window and makes it again. A page therefore gives what it must keep in `state()` and takes it back in `setState()`; anything new that a user can enter or set on a page belongs in there.
  - The language decides about texts and dates. Digits, decimal points and digit grouping are those of the system (`QLocale()`), whatever the language.
  - Every string shown goes through `tr()` or `QCoreApplication::translate()`. Text kept in a table (a `constexpr` array, a static map) is marked `QT_TRANSLATE_NOOP("Context", "...")` and translated where it is shown, with the same context; without the marker `lupdate` never sees it. Never put the marker inside the call, `tr(QT_TRANSLATE_NOOP(...))`: `lupdate` skips that without a word.
  - Whole sentences only: never build one from translated pieces (`tr("Failed to %1")` filled with a verb, `tr("a") + tr("b")`), and keep spaces and punctuation inside the translated text. Values go in with `%1` placeholders.
  - Counts use plural forms, `tr("%n values", nullptr, n)`, with n == 1 as its own string: the English template gets no plural forms (`NO_GENERATE_PLURALS_TS_FILE`), so English shows the `%n` text as written.
  - Numbers, dates and times go through `QLocale` (`QLocale().toString(...)`, `%L1`), upper case through `QLocale().toUpper()`, and sorting of shown names through `QString::localeAwareCompare()`.
  - A string a translator could misread (a date format, a phrase that completes another sentence, a lone word) gets a `//:` comment on the line before it.
  - Size UI to the translated text, never to the English width.
  - **Right to left** (Arabic, Hebrew, Persian, Urdu): layouts mirror by themselves; what is placed or painted by hand goes through `QStyle::visualRect()` and `QStyle::visualAlignment()`. Numbers and formulas read from left to right in every language, so keypads, displays, graphs and calculations set `Qt::LeftToRight`. A `QPainter` takes the app's direction and not the widget's: call `painter.setLayoutDirection(layoutDirection())`. `Localization::leftToRight()` wraps a formula or a unit that stands inside a text.
- **Keyboard shortcuts** are those of the Windows calculator (the `KeyboardShortcutManager` entries in its `Resources.resw`), except that `Ctrl+Y` is redo. Those of the window are handled in `MainWindow::handleWindowKey()`, before a text field can take them for text. The README lists them all.
- **Wide windows** follow the Windows calculator: from `WIDE_WIDTH` the history and memory stay open beside the keys (except in Graphing, which needs the width: `CalcPage::docksPanel()`), the converter puts its keypad beside the values, and the keys' labels grow with the keys. Pages without keys (date, statistics, settings) stop growing at their `MAX_WIDTH` and stay in the middle.
- **Language**: American English only: variable names, comments, and default/fallback text strings (e.g. `color` not `colour`, `canceled` not `cancelled`, `initialize` not `initialise`)
- **No em dashes**: never write the em dash (U+2014, including the `\u2014` escape) in UI strings, code comments, or documentation. Use a comma, colon, semicolon, parentheses, or a separate sentence instead; in code comments a spaced hyphen (` - `) is also fine, matching the existing code. The one exception is a lone dash shown as an empty-value placeholder.

### Code Style

- **No if-init syntax**: do not use `if (init; condition)`; declare the variable on a separate line before the `if`:
  ```cpp
  // OK
  QHBoxLayout* hl = qobject_cast<QHBoxLayout*>(layout());
  if (hl != nullptr) { ... }

  // Not OK
  if (auto* hl = qobject_cast<QHBoxLayout*>(layout()); hl != nullptr) { ... }
  ```
- **Constant placement**: declare `constexpr` constants above the function or class that uses them, not inside function bodies. For `.cpp` files use an anonymous namespace; for class-scope constants use `static constexpr` members. For header-only free functions where an anonymous namespace is inappropriate (Clang-Tidy warns), use a named inner namespace (e.g. `namespace Detail`) or promote them to class-scope `static constexpr` members if a class is nearby.
- **Magic numbers**: never use numeric literals inline; define named constants using `constexpr` (or `static constexpr` at class scope) with `UPPER_SNAKE_CASE` names:
  ```cpp
  // OK
  constexpr int SIDEBAR_WIDTH = 64;
  constexpr int NAV_ICON_SIZE = 24;
  m_sidebar->setFixedWidth(SIDEBAR_WIDTH);

  // Not OK
  m_sidebar->setFixedWidth(64);
  ```
  String and boolean literals are exempt. Enumerators (which already have names) are also exempt. The literal `0` is also generally exempt when used as a neutral zero (e.g. empty margins, start indices, zero spacing). Only name it when `0` carries domain-specific meaning (e.g. "feature disabled" sentinel).

- **Brace style**: GNU/Allman (opening brace on its own line for functions, classes, and control structures)
- **`auto`**: avoid for simple/obvious types; use explicit types (e.g. `int count = 0;`, `QString name = ...`). `auto` is acceptable where the type is verbose or deduced from a template (e.g. range-for over complex containers, structured bindings)
- **Loop bodies**: ALL loops (`for`, `while`) must use curly braces. No single-line unbraced loops, no exceptions
- **No `do`/`while` loops**: use a `while` loop instead
- **`switch` case bodies**: `case` labels are indented one level inside the `switch` block; the body always starts on the next line after the label:
  ```cpp
  // OK
  switch (state)
  {
      case Updater::State::Ready:
          showRestart();
          break;

      case Updater::State::CheckFailed:
          showError();
          break;

      default:
          break;
  }

  // Not OK
  case Updater::State::Ready: showRestart(); break;
  ```
- **Boolean negation**: use `== false` instead of `!` in conditions: `if (ok == false)` not `if (!ok)`. Likewise prefer `== true` when it improves clarity over a bare identifier.
- **Pointer null checks**: always use `== nullptr` or `!= nullptr` explicitly; never rely on implicit pointer-to-bool conversion (`if (ptr)` or `if (!ptr)`).
- **Condition bodies**: `if`/`else` bodies must use curly braces **unless** the body is a bare `return;` (void), `return true;`/`return false;` (boolean), `break;`, or `continue;`, in which case the body may appear on the same line as the condition without braces. Everything else (including assignments, function calls, and any other return expression) must use curly braces:
  ```cpp
  // OK: bare void/boolean return, break, or continue, same line
  if (ok == false) return;
  if (m_value == value) return;
  if (found == false) return false;
  if (done) break;
  if (skip) continue;

  // Not OK: must use braces
  if (x) doSomething();                  // function call
  if (x) return m_value;                 // non-boolean return expression
  ```

## Testing

Tests live in `src/tests/` and use **Qt Test** (`QtTest/QtTest`). Each test file maps to one logical unit; the naming convention is `tst_<unit>.cpp`.

**When to write tests:** write a test for any class/function that has pure or near-pure logic: parsers, data models, config helpers, utility functions. Do **not** try to test `QWidget` subclasses or `Updater` (network-dependent); those are integration-level and are not tested here.

**How to register a new test:**

1. Create `src/tests/tst_<unit>.cpp`.
2. Add `add_qt_test(tst_<unit>)` to `src/tests/CMakeLists.txt`. The test is linked with `calc_logic`, which has everything without a window, so no source files are listed.
3. If the unit is new, add it to `LOGIC_SOURCES` in `src/CMakeLists.txt`.

**Test structure**: one `QObject` subclass per file, test slots in `private slots:`, `QTEST_MAIN` + `.moc` include at the bottom:

```cpp
#include <QtTest/QtTest>
#include "myunit.h"

class TstMyUnit : public QObject
{
    Q_OBJECT

private slots:
    void methodName_condition_expectedResult()
    {
        QCOMPARE(MyUnit::doThing("input"), QStringLiteral("expected"));
    }
};

QTEST_MAIN(TstMyUnit)
#include "tst_myunit.moc"
```

**Naming:** `methodName_condition_expectedResult` (e.g. `parseList_emptyInput_returnsNothing`).

**Singletons in tests** (`AppConfig`, `HistoryStore`): call `QStandardPaths::setTestModeEnabled(true)` in `initTestCase()` and restore it in `cleanupTestCase()` to keep tests isolated from the real user config directory. Restore any values mutated during a slot at the end of that slot.
