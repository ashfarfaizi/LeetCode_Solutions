# cli-todo

`todo`, a small command-line task list written in C++17 with no
dependencies beyond the standard library. Tasks live in a plain text file
that is easy to read, diff and keep in version control.

```
todo [-f FILE] add [-p LEVEL] TEXT...  # add a task, prints its id
todo [-f FILE] list [--pending | --done] [-p LEVEL]  # show tasks, highest priority first
todo [-f FILE] done ID...    # mark tasks as done
todo [-f FILE] done --all    # mark every pending task as done
todo [-f FILE] done --match TEXT...  # mark pending tasks containing TEXT as done
todo [-f FILE] undo ID...    # mark done tasks as pending again
todo [-f FILE] undo --all    # mark every done task as pending again
todo [-f FILE] undo --match TEXT...  # reopen done tasks containing TEXT
todo [-f FILE] rm ID...      # delete tasks
todo [-f FILE] rm --match TEXT...  # delete tasks containing TEXT
todo [-f FILE] edit ID TEXT  # replace a task's text
todo [-f FILE] append ID TEXT  # add TEXT to the end of a task
todo [-f FILE] prepend ID TEXT # add TEXT to the start of a task
todo [-f FILE] sub ID OLD NEW  # replace every OLD in a task's text with NEW
todo [-f FILE] dup ID        # copy a task as a new pending task
todo [-f FILE] pri ID LEVEL  # change a task's priority
todo [-f FILE] pri --match LEVEL TEXT...  # change priority of tasks containing TEXT
todo [-f FILE] find [--pending | --done] TEXT  # tasks containing TEXT (any case)
todo [-f FILE] next          # show the task to work on next
todo [-f FILE] count [--pending | --done]  # print just the number of tasks
todo [-f FILE] stats         # counts of done/pending tasks by priority
todo [-f FILE] clear         # delete all completed tasks
todo [-f FILE] export --md   # print the list as a Markdown checklist
todo [-f FILE] export --csv  # print the list as CSV for spreadsheets
todo [-f FILE] export --json # print the list as a JSON array
todo [-f FILE] import --md < FILE  # add tasks from a Markdown checklist
todo help                    # print usage (also --help, -h)
```

`find` prints matching tasks in the same order as `list` and exits with
status `1` when nothing matches, so it can be used in scripts. As with
`list`, `--pending` or `--done` (given before the text) restricts the
search to unfinished or finished tasks: `todo find --pending invoice`.

`import --md` reads a Markdown task list from standard input and adds each
`- [ ]` / `- [x]` item as a new task (ids are assigned fresh). Bold items
become high priority and `_italic_` ones low, matching `export --md`, so
`todo -f a.txt export --md | todo -f b.txt import --md` copies a list.
Headings and other lines are ignored.

`list --pending` shows only unfinished tasks and `list --done` only
finished ones. `-p LEVEL` keeps only tasks of that priority and can be
combined with either flag, in any order. `clear` prints how many tasks it removed; ids of cleared
tasks are not reused.

`LEVEL` is `high`, `normal` (the default) or `low`, or just `h`, `n`, `l`.
`list` shows high-priority tasks first, then normal, then low; within a
level tasks keep the order they were added.

The list is read from `-f FILE`, else `$TODO_FILE`, else `./todo.txt`. A
missing file is treated as an empty list and created on the first change.
Saves go through a temporary `FILE.tmp` that is renamed into place, so an
interrupted write never leaves a half-written list.

```
$ todo add buy milk
added 1
$ todo add call mum
added 2
$ todo done 1
$ todo list
[x] 1  buy milk
[ ] 2  call mum
$ todo edit 2 call mum
$ todo append 2 back
$ todo rm 1
$ todo add -p high pay rent
added 3
$ todo list
[ ] 3  (high) pay rent
[ ] 2  call mum back
```

`next` prints the single pending task that `list` would show first. When
nothing is pending it prints `nothing to do` and exits `1`.

`done`, `undo` and `rm` accept several ids. Every id is checked first: if
any is unknown nothing is changed and the command exits `1`.
`done --all` marks every pending task done in one go and prints how many
it changed. `done --match TEXT` does the same for just the pending tasks
whose text contains `TEXT` (any case, as with `find`), so
`todo done --match invoice` closes every invoice task at once.
`rm --match TEXT` deletes every task, pending or done, whose text contains
`TEXT` and prints how many it removed; run `todo find TEXT` first to see
what would go. Ids of removed tasks are not reused.
`undo --all` is its inverse: it reopens every completed task
(handy for resetting a recurring checklist) and prints how many it changed;
`undo --match TEXT` reopens only the completed tasks whose text contains `TEXT`.
`pri --match LEVEL TEXT` sets the priority of every task whose text contains
`TEXT` (e.g. `todo pri --match high invoice`) and prints how many changed;
tasks already at that level are not counted.

`count` prints only a number (all tasks, or just pending or done ones), so
it drops straight into a shell prompt or status bar:
`PS1='[$(todo count --pending)] $ '`. It always exits `0`, even for `0`.

`dup ID` adds a new pending task with the same text and priority as task
`ID` (done or not) and prints its id, like `add`. It is the quick way to
repeat a recurring chore: `todo dup 4` after finishing "water plants".

`export --md` writes the list, in `list` order, as a Markdown task list
(`- [ ]` / `- [x]`) that renders as a checklist on GitHub. High-priority
tasks are bold, low-priority ones italic, and Markdown punctuation in task
text is escaped.

`export --csv` writes the same rows as CSV (RFC 4180, CRLF line endings)
with an `id,done,priority,text` header, `done` as `yes`/`no` and the
priority spelled out, ready to open in a spreadsheet. Text containing a
comma or quote is quoted.

`export --json` writes the same rows as a JSON array with one object per
line, `{"id":3,"done":false,"priority":"high","text":"pay rent"}`, for use
with `jq` or other tools. An empty list prints `[]`.

`help` prints the usage summary to standard output and exits `0`; a usage
error prints the same summary to standard error.

Exit status is `0` on success, `1` for an unknown task id or an unreadable
or malformed file, and `2` for a usage error.

## File format

```
# cli-todo v2
# next-id 3
1	1	N	buy milk
2	0	H	pay rent
```

A header line, then one `id<TAB>done<TAB>priority<TAB>text` line per task,
with priority `L`, `N` or `H`. Older `# cli-todo v1` files (no priority
column) still load, with every task at normal priority, and are rewritten
as v2 on the next change. The `# next-id` line records the id counter, so
ids are never reused, even for tasks that were removed or cleared before
the file was reloaded. Lines starting with `#` and blank
lines are ignored.

## Build and test

```
make          # builds build/todo and runs all tests
make test     # unit tests (tests/tests.cpp) + CLI smoke tests (tests/cli.sh)
make clean
```

Or without make:

```
g++ -std=c++17 -Wall -Wextra -O2 -Isrc src/*.cpp -o todo
```

## Layout

- `src/todo.hpp`, `src/todo.cpp` — `TodoList` model, load/save
- `src/main.cpp` — command-line interface
- `tests/` — unit tests and CLI smoke tests
