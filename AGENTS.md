# Agent notes — WordV

This file is the source of truth for **development**. [README.md](README.md)
is the source of truth for **new users**. Read this first when changing the
program.

All development is on `development` (see [Git](#git)).

WordV has no version number. Do not add a version, a `--version` flag, or a
version-bump step unless the user asks.

## Keep README.md and AGENTS.md current

**Every commit that would make either file stale must update it in the same
change, even when the user does not ask.** Do not wait for a docs pass.

Update **README.md** when the user-facing story changes: what the program is,
how it works, commands, examples, build/install, warnings, or license.

Update **AGENTS.md** when the development contract changes: CLI behavior,
input/output, algorithms, layout, tests, dependencies, conventions, asserted
error strings, help text, or the git workflow.

README stays high-level and interesting. This file stays complete enough that
an agent can implement or review a change without inventing a contract. If
they would disagree after the commit, the commit is not done.

README tells users how to install, which lists ship, what the seven steps
do, which suffixes and leet letters exist, and how large a run is. The `-p`
examples there are `1`, `6,7`, `1-5`, and `1-7`. Exact loops, format
strings, error strings, and the counts 167001 and 835005 stay in this file.
If a user-facing sentence and this file disagree, this file wins and the
README is updated to follow.

## Product

`wordv` is a password auditing tool. It reads one word list and writes
candidate passwords, one per line, on stdout, so an audit can see which
passwords are weak or guessable.

There is one command. There is no subcommand, no config file, and no
environment variable. The list comes from stdin when stdin is not a terminal
and `-l` is omitted. Otherwise it is an installed list: `-l` names it, and
the default name is `common1000`. Which transforms run is `-p`. The candidate
stream is always stdout. Errors go to stderr and exit 1.

Each list line is expanded on its own. Words are not joined with each other.
The stored case is not a step; every step case-folds first.

Out of scope unless the user asks: dual-word joins, the old linked list, a
1965–2022 year window, trailings on leet lines, deduplication, a free-form
`-l` path, sorting `-s`, `setlocale`, a help or version flag, man pages, and
a test harness. A list that is not installed under `WORD_LIST_DIR` is
supplied on stdin.

## Hard rules

1. Candidates are lines on stdout. Errors are the strings under [Errors](#errors) on stderr. Never mix them. Leave `opterr` at its default.
2. The live matrix is the contract: step bits, case folds, suffix families, leet map, order, and format strings below. A cleanup that changes a line is a behavior change.
3. Do not deduplicate. One-character reverses repeat the unreversed step. Steps 6 and 7 can emit the same leet line. Overlapping steps stay overlapping.
4. `-p` selects a set. Emission order is always step 1, then 2, then 3, then 4, then 5, then 6, then 7, for one word, then the next word. The order of numbers in the spec does not change that.
5. The first `-p` replaces the default (steps 1–7). Later `-p` flags OR in. `-p 6` is only step 6.
6. Leet lines are the substituted forms only. No bare word, no digit, no special, on steps 6 and 7.
7. A map string is a list of one-byte alternatives. `"4@"` means the byte `4` or the byte `@`, not the two-byte string `4@`.
8. `WORD_LIST_DIR` is the absolute string in `src/main.h`, and that `#define` is unconditional. `make prefix=…` does not retarget it. A compiler `-DWORD_LIST_DIR` is overwritten by the header. Do not “fix” either unless the user asks.
9. There is no test suite and no help text. Do not add either unless the user asks.
10. Do not generate `common1000` or any larger list. One step on one word is 167001 lines. Leet grows as Π(1 + alternatives) − 1 over mappable letters. Smoke-check with one short word, or leet on a word with one or two mappable letters.
11. Word lists under `lists/` are source data. Do not reformat, sort, or regenerate them unless the user asks.
12. All development is on `development`. The user’s words **commit**, **push**, and **deploy** mean the steps under [Git](#git). Do not commit development work on `master`.

## Layout

```
src/main.c        CLI, list load, -p parser
src/main.h        WORD_LIST_DIR, DEFAULT_WORD_LIST
src/trans.c       case fold, reverse, trailings, leet
src/trans.h       trans_init, trans_permute
lists/            one entry per line, filename is the -l name
Makefile
README.md
LICENSE           GPL-3.0-or-later
```

`src/wordlist.c` and `src/wordlist.h` are gone. The Makefile links
`trans.o` and `main.o` only.

`bin/` and `obj/` are build output. `.gitignore` ignores their contents. Do
not commit them.

`mandir`, `sbindir`, `includedir`, and `exec_prefix` are declared in the
Makefile and unused. Leave them.

## Build and install

C, GNU Make, gcc, libc. No extra libraries. Unix only. The code uses POSIX
`getopt`, `getline`, `isatty`, and `dirent`. Do not add `-std=c11` (or any
`-std=c*`) without the feature macros those calls need. The default GNU
dialect is the one that builds.

```
CC ?= gcc
CFLAGS ?= -Wextra -Wall -iquote$(SRC)
```

`prefix ?= /usr/local`. `bindir` is `$(prefix)/bin`. `datadir` is
`$(prefix)/share`.

| Target | What it does |
|---|---|
| `make` / `make all` | Build `bin/wordv` |
| `make clean` | Remove `bin/` and `obj/` |
| `make install` | Copy every file in `lists/` to `$(DESTDIR)$(datadir)/wordv` and install `bin/wordv` into `$(DESTDIR)$(bindir)` |
| `make uninstall` | Remove those installed binaries and `$(DESTDIR)$(datadir)/wordv` |

`DESTDIR` is supported and empty by default. List files are copied with `cp`
(mode follows the umask). The binary is installed with `install`.

The binary does not look at `lists/` in the repo and does not look next to
the executable. It opens `WORD_LIST_DIR` from `src/main.h`:

```c
#define WORD_LIST_DIR     "/usr/local/share/wordv/"
#define DEFAULT_WORD_LIST "common1000"
```

A default `make install` (prefix `/usr/local`, empty `DESTDIR`) is the only
install that puts the lists where the binary searches. Any other `prefix` or
a non-empty `DESTDIR` installs lists somewhere the binary will not open.
Do not `sudo make install` unless the user asks.

To smoke-check without installing over `/usr/local`, point `WORD_LIST_DIR`
at a temporary directory for that build and restore the header afterward.
Do not leave the override in the tree.

## CLI

```
wordv [-l NAME] [-s] [-p SPEC]...
```

| Invocation | Result |
|---|---|
| `wordv` | Steps 1–7 of `common1000`, when stdin is a terminal |
| `wordv -l NAME` | Steps 1–7 of `WORD_LIST_DIR` + `NAME`. Stdin is not read |
| `cat FILE \| wordv` | Steps 1–7 of `FILE`. Same for `wordv < FILE`. Only when `-l` is omitted |
| `wordv -s` | Print each name in `WORD_LIST_DIR` and exit 0 |
| `wordv -p SPEC` | Run only the steps in `SPEC` (and in later `-p` flags) |

`getopt` optstring is `"l:sp:"`. `-l` and `-p` require an argument. `-s`
takes none. `-p` may be repeated.

`-s` returns as soon as it is parsed. Later argv is not read. `-l` does not
change what `-s` prints. An unknown option before `-s` is an error and `-s`
does not run.

Leftover operands are ignored. There is no `-h`, `--help`, or usage text.
Do not add one unless the user asks.

`-l` joins `WORD_LIST_DIR` and the name with no extra separator. The
directory string already ends in `/`. The name is a filename, not a path.
`wordv -l ../something` is whatever `fopen` does with that string; do not
add path checks unless the user asks.

When `-l` is omitted and `isatty(STDIN_FILENO)` is false, the list is
stdin. That covers a pipe, a redirect (`wordv < FILE`), and any other
non-terminal stdin. `-l` wins over that: the named installed list is
opened and stdin is not read. A terminal with no `-l` still opens
`common1000`. Stdin is how a list outside `WORD_LIST_DIR` is supplied.
There is no `-` filename and no extra flag. Do not `fclose` stdin. EOF
and a `getline` error both end the loop and exit 0. An empty stdin is
success with no output. `-s` returns before any list is read.

### `-p` grammar

`SPEC` is a comma-separated list of numbers and ranges. Space and tab are
skipped around commas and dashes. A range is inclusive and unordered:
`1-5` and `5-1` are the same set. `01` is step 1. The value must land in
1–7. `0`, `8`, a trailing dash, a trailing comma, an empty spec, and a
space used as a separator (`1 2`) are `Invalid command option(s).`

The mask starts as steps 1–7. The first `-p` sets the mask to empty, then
ORs its spec. Each later `-p` ORs. `wordv -p 6 -p 7` is steps 6 and 7.
`wordv -p 1-7` is every step, the same set as no `-p`. Bits outside 1–7
cannot be set from the CLI. A bad `-p` spec shuts down; it does not fall
back to the default.
Adding a step 8 means changing `parse_step_num` in the same change.

## Word lists

Shipped names (the filename is the `-l` argument):

| File | Role |
|---|---|
| `common1000` | Default. 1000 entries. The last line has no newline |
| `common10000` | Longer common-word list |
| `password` | Common passwords |
| `cap` | Short capitalized list |
| `alnum` | Alphanumeric tokens |
| `acronym` | Tokens with symbols |
| `lower` | Large lowercase list |
| `mixed` | Large mixed-case list |
| `dictionary` | Large dictionary |
| `cracklib-small` | Cracklib subset |
| `cracklib-words` | Full cracklib list. Do not generate it |

Format: one entry per line. `getline` starts with a null buffer and `n` of
0, and reuses that buffer. The same loop reads an opened list and stdin.
Trailing `\n` and `\r` are both stripped, from the end, repeatedly. The
final line need not end in a newline. A line that is empty after that
strip is skipped. A line of spaces is kept. Order in the file is order of
emission. There is no comment syntax.

`-s` is `readdir` of `WORD_LIST_DIR`. Names starting with `.` are skipped.
Order is directory order, not sorted. One name per line (`puts`). A missing
directory is the error below.

## Generation

`trans_permute` runs every selected step on the current line before the
next line is read. Output is `printf` of one candidate and `\n`. No header,
no quotes, no flush calls. Stdio buffering is the C default.

Case fold is `tolower` / `toupper` of an `unsigned char`. The program does
not call `setlocale`, so this is the C locale. Do not add `setlocale`.

`str_first_upper` lowercases the whole buffer, then uppercases byte 0.
`str_reverse` swaps bytes. A string shorter than 2 bytes is unchanged.
Reverse runs after the case fold.

The working buffer is `char buf[512]` (`WORD_BUF`). A null word, an empty
word, or a word with `len + 6 > 512` (length 507 or more) is skipped with
no output and no error. The `+ 6` is room for a 4-digit suffix, one
special, and the NUL. Leave that bound.

### Steps

| Bit | Fold | Then |
|---|---|---|
| 1 | lower | `emit_form` |
| 2 | upper | `emit_form` |
| 3 | first-upper | `emit_form` |
| 4 | lower, then reverse | `emit_form` |
| 5 | upper, then reverse | `emit_form` |
| 6 | lower | `emit_leet` |
| 7 | upper | `emit_leet` |

Default mask: bits 1 through 7. The first `-p` replaces that mask, so a
bit stays off unless the spec names it.

### `emit_form`

Print the folded word, then the trailings, in this order:

| Family | Loop | Format |
|---|---|---|
| none | once | `%s` |
| digit | 0 through 9 | `%s%d` |
| two digits | 0 through 99 | `%s%02d` |
| three digits | 0 through 999 | `%s%03d` |
| four digits | 0 through 9999 | `%s%04d` |
| one special | the 14 specials | `%s%c` |
| two specials | 14 × 14, first special outer | `%s%c%c` |
| digit, then special | digit 0–9 outer | `%s%d%c` |
| special, then digit | digit 0–9 inner | `%s%c%d` |
| two digits, then special | 0–99 outer | `%s%02d%c` |
| three digits, then special | 0–999 outer | `%s%03d%c` |
| four digits, then special | 0–9999 outer | `%s%04d%c` |

Specials, in order:

```c
'!', '@', '#', '$', '%', '^', '&', '*', '-', '_', '+', '=', '~', ' '
```

The last entry is a space. Lines may end in a space, or have a space before
a trailing digit. Keep it.

`%d` and `%02d` both run, so `word0` and `word00` are different lines and
both exist. Same for the 3-digit and 4-digit widths. There is no 1965–2022
window and no unpadded `%i` year loop.

### Count

One `emit_form` is

1 + 10 + 100 + 1000 + 10000 + 14 + 196 + 140 + 140 + 1400 + 14000 + 140000
= 167001 lines.

Steps 1–5 are 835005 lines per word that is short enough to emit. On
`common1000` that is 835005 × 1000 = 835005000 lines. The default mask
also runs steps 6 and 7. On that list those two steps add 40986 lines
(20493 per leet step), so a default run is 835045986 lines. README rounds
each form step to “about 167,000” and that default run to “about 835
million”. Do not trim the matrix to match a rounder number.

### Leet

`trans_init` fills `leet_map` for both cases. A map string’s bytes are
alternatives for that one character:

| Letters | Alternatives, in order |
|---|---|
| `a` `A` | `4` `@` |
| `b` `B` | `8` |
| `e` `E` | `3` |
| `g` `G` | `6` `9` |
| `i` `I` | `1` `!` |
| `l` `L` | `1` |
| `o` `O` | `0` |
| `s` `S` | `5` `$` |
| `t` `T` | `7` |

Every other byte stays as the case-fold left it. If the folded word has no
mappable letter, that step prints nothing.

Otherwise emit every non-empty subset of the mappable positions. Line count
for one leet step is Π(1 + length of that letter’s map string) − 1.
`a` is `4` then `@` (2 lines). `password` is 53 lines. `ab` is `4b`, `@b`,
`a8`, `48`, `@8`.

Order: combinations of positions in lexicographic left-to-right order. The
size-1 subsets come before the size-2 subsets, and so on. Inside one
combination the left position’s alternatives change slowest and the right
position’s change fastest. Alternatives are tried in the map-string order.
Unchosen mappable letters stay as the folded character. After each printed
line the buffer is restored.

Step 6 leets the lowercase word. Step 7 leets the uppercase word. The
replacement bytes are the same; the letters that were not replaced differ
by case. `Ab` on step 7 is `4B`, `@B`, `A8`, `48`, `@8`.

## Errors

`main_shutdown` prints `Shutting down. Reason: %s\n` and `exit(1)`. Success,
including an empty list, an empty stdin, or a list whose every word was
skipped, is exit 0. A `getline` failure is the end of the list, on a file
or on stdin, and there is no stderr for it.

GNU `getopt` still prints its own line first, because `opterr` is left on.
The prefix is `argv[0]`.

| When | stderr, in order |
|---|---|
| Unknown option, printable `optopt` | `<argv0>: invalid option -- 'X'` then `Unknown option '-%c'.\n` then `Shutting down. Reason: Invalid command option(s).\n` |
| Missing `-l` or `-p` argument | `<argv0>: option requires an argument -- 'X'` then `Unknown option '-%c'.\n` then the same shutdown line |
| Unknown option, non-printable `optopt` | `Unknown option character '\\x%x'.\n` then the same shutdown line |
| Bad `-p` spec | `Shutting down. Reason: Invalid command option(s).\n` and no “Unknown option” line |
| Path `malloc` fails | `Shutting down. Reason: Out of memory.\n` |
| `fopen` fails | `Shutting down. Reason: Word list not found.\n` (the path buffer is freed first) |
| `opendir` fails in `-s` | `Shutting down. Reason: Couldn't open word list directory.\n` |

There is no distinct “option requires an argument” string of the program’s
own. That sentence comes from `getopt`.

## Git

Development happens on **`development`**. `master` is the published line. Do not
commit development work on `master`. Do not invent extra feature branches unless
the user asks.

If `development` does not exist, create it from `master` and switch to it before
editing. If the checkout is not `development` when starting work, switch to `development`
first.

These user words are the contract. Do not treat “land it” or “ship it” as
substitutes unless the user clearly means one of the verbs below.

### commit

Commit **all** current wordv work onto `development`.

1. Switch to `development` if needed (create from `master` if missing).
2. Stage the project files that belong in the change. Do not leave related
   edits uncommitted. Do not add `bin/`, build artifacts, or secrets.
3. Create the commit on `development`.
4. Do not merge to `master`. Do not push.
5. If the worktree is already clean, say so. Do not create an empty commit.

### push

Publish `master` to `origin`.

1. If the worktree is dirty, perform the **commit** steps first (all work
   onto `development`).
2. `git checkout master`
3. `git merge development` (fast-forward when possible; a merge commit is fine if
   `master` has unique commits). Do not rebase unless the user asks. Do not
   force-push.
4. `git push origin master`
5. `git checkout development` so further work stays on `development`.
6. Do not push `development` unless the user asks.
7. If the merge conflicts, stop and report. Do not invent a resolution.
8. If `development` has nothing that `master` lacks, still push `master` when it is
   ahead of `origin/master`; otherwise say that `origin/master` is already
   up to date.

### deploy

Perform **commit** then **push**: commit all work on `development`, merge `development` into
`master`, push `master` to `origin`, return to `development`.

## Conventions

- C, GNU Makefile, no bundled libraries. Match the surrounding style: tabs, and the function-brace placement already in the file you edit.
- A new step is a new bit in `trans_permute`, a new ceiling in `parse_step_num`, a README `-p` example when users can ask for it, and a row in this file, in the same change.
- A new shipped list is a new file in `lists/`. It shows up in `-s` after install. No registry.
- Keep the README examples working: `wordv`, `wordv -s`, `wordv -l password`, `wordv > guesses.txt`, `cat wordlist | wordv`, and `wordv -p 1`, `-p 6,7`, `-p 1-5`, `-p 1-7`.
- Development is on `development`. **commit** / **push** / **deploy** follow [Git](#git).
