Like this project? Consider sponsoring me: [https://github.com/sponsors/bartobri](https://github.com/sponsors/bartobri)

# WordV

WordV is a password auditing tool for finding weak or guessable passwords.
It takes a list of words and writes the variations people commonly choose,
one candidate per line. A password that shows up in that output is one an
audit should treat as easy to guess.

Those variations are the small changes people make to a word: a capital
letter, the word reversed, a year or a digit on the end, a symbol, or a
letter swapped for a digit. WordV applies them to every word in a list.
The default run of the built-in 1000-word list is about 835 million lines,
so write the output to a file.

## Install

You need `git`, `gcc`, and `make`.

```
git clone https://github.com/bartobri/wordv.git
cd ./wordv
make
sudo make install
```

That installs the `wordv` binary in `/usr/local/bin` and the word lists in
`/usr/local/share/wordv`. Installed lists are read from that directory,
including when you run `bin/wordv` straight from the build.

Uninstall:

```
sudo make uninstall
```

## Word lists

The default list is `common1000`, a thousand common English words. `-s`
prints the lists installed on the machine:

```
wordv -s
```

`-l` picks a different one by filename:

```
wordv -l password
```

| List | What it is |
|---|---|
| `common1000` | The default. A thousand common words |
| `common10000` | A longer common-word list |
| `password` | Passwords people actually use |
| `cap` | A short list of capitalized names |
| `alnum` | Letters and digits |
| `acronym` | Short tokens, often with symbols |
| `lower` | A large lowercase list |
| `mixed` | A large mixed-case list |
| `dictionary` | A large dictionary |
| `cracklib-small` | A CrackLib subset |
| `cracklib-words` | The full CrackLib list. Much larger than the others |

## What it generates

Each word is handled on its own, in list order. The original spelling is
folded first, then decorated. The default run is all seven steps.

| Step | Result |
|---|---|
| 1 | The word in lowercase |
| 2 | The word in uppercase |
| 3 | The first letter capitalized and the rest lowercase |
| 4 | Lowercase, then reversed |
| 5 | Uppercase, then reversed |
| 6 | Leet substitutions of the lowercase word |
| 7 | Leet substitutions of the uppercase word |

Steps 1–5 print the folded word and then the same word with a suffix:

- a digit, `0` through `9` (`password0`)
- two, three, and four digits, written with leading zeros (`password00`, `password007`, `password2024`)
- one symbol, or two symbols
- a single digit with a symbol on either side (`password1!`, `password!1`)
- a longer number with a symbol after it (`password007!`)

The symbols are `! @ # $ % ^ & * - _ + = ~` and a space, so some lines end
with a space.

Steps 6 and 7 print only the leet forms. Each of these letters can be
replaced, and every combination is emitted:

| Letter | Becomes |
|---|---|
| a | `4` or `@` |
| b | `8` |
| e | `3` |
| g | `6` or `9` |
| i | `1` or `!` |
| l | `1` |
| o | `0` |
| s | `5` or `$` |
| t | `7` |

Other characters stay as they are. From `password`, step 6 begins:

```
p4ssword
p@ssword
pa5sword
pa$sword
pas5word
pas$word
passw0rd
```

Leet on a long word full of those letters gets very large. It is part of
the default run. `-p 1-5` leaves it off.

Blank lines are skipped. A word longer than 506 characters is skipped.

## Usage

WordV prints candidates on standard output. Save them and compare them with
the passwords under audit:

```
wordv > guesses.txt
```

A pipe or a redirect is the list when `-l` is omitted:

```
cat wordlist | wordv
```

`-p` chooses steps. A range and a comma list both work. The first `-p`
replaces the default, so `-p 6` is only leet. A second `-p` adds steps.

```
wordv -p 1
wordv -p 6,7
wordv -p 1-5
wordv -p 1-7
```

Each of steps 1–5 is about 167,000 lines per word. On `common1000` the
default run, leet included, is still about 835 million lines, because leet
on that list is small next to the suffixes. Use `-p` and `-l` to aim at a
smaller run while you are trying things out.

## License

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Free
Software Foundation; either version 3 of the License, or (at your option)
any later version. See [LICENSE](LICENSE) for the details.
