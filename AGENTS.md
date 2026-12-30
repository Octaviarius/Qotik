# Working on Qotik

Qotik is a small C++11 event core. Start with the [README](README.md).
See the [architecture](docs/Architecture.md) for the proposed design.

## Development

- Use standard C++11 and the C++ standard library. Keep the core independent
  of Qt, third-party libraries, code generators and compiler extensions.
- Write all documentation, code comments, examples, diagnostics and Git commit
  messages in English. Distinguish implemented features from planned behavior.
- Prefer small Python scripts for repetitive work. Batch independent checks
  and validate the results automatically.
- Before committing, review the staged changes and run `git diff --cached --check`.
  For code changes, build in C++11 mode and run the relevant tests.
  Keep unrelated changes out of the commit.

## Qotik coding prompt

Write and review Qotik code in the style of Qt. Follow the
[Qt coding style](https://wiki.qt.io/Qt_Coding_Style) and
[Qt API design principles](https://wiki.qt.io/API_Design_Principles).
Apply the following Qotik conventions wherever they differ from Qt.
Write documentation, code comments and commit messages in English.
Follow the [feature workflow](#features) and [commit rules](#commits) below.

- Use the lowercase C++ namespace `qotik`. Keep type names unprefixed inside it,
  for example `qotik::EventLoop`. Prefix public macros with `QOTIK_`.
- Give each public type, operation and header a clear purpose. Name operations
  for what they do. Keep implementation helpers and utilities private. Group
  related operations together and avoid catch-all APIs such as `Helpers` or `Utils`.
- Write detailed Doxygen comments in English for the entire public API,
  including overloads, nested types, enum values, macros and protected hooks.
  Start with `\brief`. Explain how and when to use the API, ownership,
  threading, side effects, failure cases and exceptions where applicable.
  Document parameters, template arguments and results. Include short C++11
  examples for behavior that is hard to infer from the declaration.
- Define Doxygen groups in `docs/Groups.dox`. In each public header, use
  `\addtogroup` and wrap the related declarations in one shared block with
  `/** \{ */` and `/** \} */`. Run `doxygen Doxyfile` and verify the examples
  when changing API documentation.
- Use `UpperCamelCase` for types and enum values. Use `lowerCamelCase` for
  functions, methods, signals, slots, parameters and variables. Treat acronyms
  as words, as in `XmlReader`, `readXml()` and `eventId`.
- Name functions for their effect. Use `interval()`, `setInterval()` and
  `intervalChanged` for a property and its notification. Use predicates such
  as `isActive()` and `hasPendingEvents()` for boolean queries.
- Use `#pragma once` in every C++ header.
- Use `UpperCamelCase` file stems for headers, sources, tests and documentation.
  Choose the shortest clear name using complete words. Avoid abbreviations,
  redundant qualifiers and module names already present in the path.
  Match a class to its files, for example `EventLoop.h`, `EventLoop.cpp` and
  `EventLoopTest.cpp`. Name shared headers by purpose, such as `ClassMacros.h`.
  Keep directory names lowercase and preserve conventional filenames such as
  `README.md`, `AGENTS.md`, `CMakeLists.txt` and `.clang-format`.
  Match the spelling and case of paths in includes, CMake files and links.
- The root [`.clang-format`](.clang-format) takes precedence over Qt formatting
  examples. It sets four-space indentation, a 120-column limit, opening braces
  on separate lines for functions and control statements, and type-aligned
  pointers and references such as `Object*` and `const Event&`.
- Leave one blank line between independent brace-delimited blocks, including
  inline methods in headers, test functions and standalone scopes. Separate
  a closing brace from the next declaration, its documentation or the next
  statement. Keep attached clauses such as `else` and `catch` with their
  preceding block. Run `cmake --build --preset check-format` after formatting.
- Group statements by purpose. Keep related statements together and separate
  successive groups with one blank line. Review the grouping after formatting.
- Format changed C++ files with `clang-format --style=file -i <files>`.
  Verify with `clang-format --style=file --dry-run --Werror <files>`.
  Review names and file paths separately because the formatter cannot check them.

### Example

```cpp
void updateInterval(int interval)
{
    if (interval < 0)
    {
        return;
    }

    if (interval == m_interval)
    {
        return;
    }

    m_interval = interval;
    restartTimer();

    intervalChanged(interval);
}
```

## Features

Only a concrete change in functionality gets a feature ID. Standalone
documentation, formatting and other small maintenance changes keep the
existing naming convention and consume no number.

Use the [roadmap](docs/Roadmap.md) as the project-wide feature register.
Each feature has one stable ID in the form `FEATURENAME-number`.

- Choose a short, descriptive uppercase name, such as `GEOMETRY` or `FONT`.
- Use one sequence across all names, modules and milestones. For an existing
  feature use its assigned ID. For a new feature take the highest number in the
  register plus one and pad to at least three digits. Planned features already
  reserve their numbers. Keep completed and cancelled entries in the register.
- Keep the ID when priorities or execution order change. Record a new feature
  in the roadmap and update its status as part of the same feature branch.

## Branches

Work on `dev` by default. Keep `main` and `dev` as permanent branches.
Use one branch per feature. Open it, implement and verify that feature, then
close it before starting the next one. Close temporary branches automatically
after checks pass unless the user asks to keep them open.

### Open a branch

1. Check the current branch and working tree. Use the current branch as the
   parent unless the user specifies another one.
2. For a feature, include the exact ID in the branch name. Use the ID itself
   by default, for example `GEOMETRY-002`. For other work use a short
   descriptive name such as `docs/roadmap`.
3. Run `git switch -c <child> <parent>`. Record the parent locally with
   `git config --local "branch.<child>.qotikParent" "<parent>"`.

### Close a branch

1. Read the parent with `git config --local --get "branch.<child>.qotikParent"`.
   If the setting is missing, use the task context. Ask if the parent is
   ambiguous. A nested branch may have a parent other than `dev`.
2. Confirm that the task changes are committed and no Git operation is pending.
   Preserve unrelated work and record the child tip.
3. Run `git switch <parent>` and `git merge --squash <child>`. Review and test
   the result, then create one commit on the parent using the format below.
4. Verify the commit and check that the child tip has not changed. Only then
   run `git branch -D <child>`. Squashing leaves the original child commits
   outside the parent history, so `git branch -d` may refuse to delete the branch.
5. Stay on the parent and check the history and working tree. If a conflict
   or a failed check interrupts the merge, keep the child until it succeeds.

## Commits

Write the action in English with an imperative verb. Write any body in English.

- Inside a feature branch, omit the feature name and number. Use an action
  such as `add point and size templates`.
- When closing a feature branch, use `FEATURENAME-number: action description`
  for the single squash commit on the parent, for example
  `GEOMETRY-002: add template geometry types to Gui`.
- For non-feature changes, keep `what: action description` on both the
  working branch and the parent. Use a lowercase component or area for
  `what`, for example `docs: update the roadmap`.
