# Patch log

Changes maintained by the Qt Creator fork, in patch order.

- **Build Qt Creator with Qbs on Windows.** Add Qbs CI and build and package CdbExt for x64 and
  x86, including its Python modules. Fix Qt 6 and libclang compatibility and Qbs plugin
  dependencies. Enable CMake builds of CdbExt and the interrupt helper with Visual Studio 2026.
  Upload binaries from the platform jobs and omit upstream MCP registry aggregation.

  Pin the patched Qbs 3.4 rolling source to a stack based on Qbs upstream commit
  `9fc17f67080944afa7349ef10566a75b9a0b5eff`. The stack supports exported object files in
  consuming products, modern MSVC C++ modes, and Visual Studio projects. It also fixes MSVC
  mutex initialization, separate Qt library directories, plugin lookup, generated moc sources,
  and resource generation with multi-config CMake.

  The Qbs patches also skip empty C++ library groups, allow generated moc includes in
  clang-tidy, remove an unused process member, and add a regression test for exported objects.
  Qbs CI downloads Qt Creator from its release archive.

  [Qbs patches used at this
  point](https://github.com/hicknhack-software/Qt-Qbs/compare/9fc17f67080944afa7349ef10566a75b9a0b5eff...bdca21a9d03a8023894282bdda642aabbeb0f631)

- **Build the GDB engine with tests disabled.** Call the test-mode check only when compiling
  with test support.

- **Recognize more C++ standard spellings in Qbs projects.** Accept draft and final C++20 and
  C++23 spellings when configuring the code model, plus the draft C++26 spelling for GCC and
  Clang.

- **Navigate diagnostics in Compile Output.** Keep Next and Previous aligned with task
  positions. Scroll to the first diagnostic when a build finishes with issues and keep Compile
  Output visible by default.

- **Show the date in the IDE snapshot version.** Include the snapshot date in CMake and Qbs
  builds. Let plugin-template CI use the upstream version to find the matching Qt Creator
  developer package.

- **Open Qbs targets in Visual Studio 2022.** Generate a Visual Studio project or debug a built
  target from the project tree.

- **Keep your place when formatting on save.** Allow more time for formatting, preserve the
  cursor and folded regions, and refresh the editor layout.

- **Keep the cursor visible after cutting text.** Scroll the editor to the cursor if the cut
  moves it out of view.

- **Preserve C++ function signatures when editing declarations.** Retain trailing return types
  and variadic arguments, including the comma before an ellipsis, when printing or rewriting a
  type.

- **Align QML and JavaScript indentation.** Indent object literals and arrow-function bodies one
  level within QML bindings, and apply consistent indentation to JavaScript object literals.
  Use the editor's continuation alignment setting for fixed-width continuation padding.

  ![Auto-indenting a QML object literal and arrow-function body](doc/patchlog/qtcreator-21-qml-indentation.gif)

- **See Git changes in the Projects tree.** Use theme colors for modified and untracked files
  and mark folders that contain changes.

  ![Saving a file highlights it in the Projects tree](doc/patchlog/qtcreator-21-git-project-tree.gif)

- **Open MSVC diagnostics at the right line and column.** Parse caret diagnostics and attach
  source context and notes to the corresponding issue.

  ![Navigating and opening MSVC caret diagnostics](doc/patchlog/qtcreator-21-msvc-diagnostics.gif)

- **Resolve brace-initialized C++ expressions.** Handle constructor expressions written with
  curly braces in the code model.

- **Hear when a long build finishes.** Set a duration threshold and choose separate media files
  for successful and failed builds.

- **Avoid an extra blank line during QML brace insertion.** Keep automatic closing-brace
  insertion consistent when pressing Return.
