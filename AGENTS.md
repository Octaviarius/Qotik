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

## Branches

Work on `dev` by default. Keep `main` and `dev` as permanent branches.
The following commands apply to temporary branches, including nested branches.

### Open a branch

1. Check the current branch and working tree. Use the current branch as the
   parent unless the user specifies another one.
2. Use the requested name or choose a short name that describes the task.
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

Use `what: action description` for every subject, including squash commits.
Start with a lowercase component or area, then a colon and a space. Describe
the change in English with an imperative verb. Write any commit body in English.

- `readme: introduce Qotik`
- `signal: disconnect expired receivers`
- `timer: wake the event loop on an earlier deadline`
