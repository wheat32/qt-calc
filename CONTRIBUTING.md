# Contributing

Pull requests and issues are welcome.

## AI-Assisted Contributions

Contributions written with the help of AI tools are welcome, provided the contributor has reviewed the output and takes responsibility for it. All code, regardless of how it was produced, must comply with the coding conventions in [AGENTS.md](AGENTS.md). AI-generated code that bypasses those conventions will be asked to be revised before merging.

## Branching and Pull Requests

- All pull requests should target the `dev` branch, not `main`
- The `main` branch is reserved for stable, tested releases
- Pull requests submitted to `main` may be retargeted to `dev`

## Translating the App

The app is translated with Qt Linguist. Each language has its file, `src/i18n/qt_calc_<code>.ts`. `qt_calc_en.ts` lists every string the app shows, in English: it is the template, not a translation.

**To correct a translation**, open the language's file in Qt Linguist, change the text and build. Most translations were made with the help of AI and not checked by native speakers, so corrections are very welcome. Some strings carry notes for translators (Linguist shows them as developer comments).

**To add a language** (Maltese, `mt`, as the example):

1. In `src/CMakeLists.txt`, add the language's code to `APP_LANGUAGES`.
2. In `src/localization.cpp`, add its code and its English name to `LANGUAGES`. That name is a string to translate like any other: translated into Maltese it is what the language calls itself, which the list in Settings shows beside the name in the current language.
3. From `src/`, run `cmake --build cmake-build-debug --target update_translations`. This creates `src/i18n/qt_calc_mt.ts` and adds the new name to all the other files. Run it again whenever the app's strings change, to bring every `.ts` file up to date.
4. Open the file in Qt Linguist, translate, and mark each string as done. A string left unfinished shows in English.
5. For the start menu and software centers, add `Name[mt]`, `GenericName[mt]` and `Comment[mt]` to `io.github.wheat32.QtCalc.desktop`, and the name and summary with `xml:lang="mt"` to `io.github.wheat32.QtCalc.metainfo.xml.in`.

The app starts in the desktop's language if it has it, otherwise in US English. To try another one, pick it in Settings; the app changes at once. Qt's own few texts follow when Qt's translations are there: the AppImage bundles them and the Flatpak's runtime has them; a source build needs them installed (on Arch, `qt6-translations`).
