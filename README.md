# mylexer

`mylexer` is a small C project that compiles a regular expression into an NFA, converts it to a DFA, minimizes the DFA, and can optionally export the automata as Graphviz DOT files or test an input string against the minimized machine.

## Features

- Thompson's Construction Algorithm
- Powerset Construction (Subset Algorithm)
- Moore's Partitioning Algorithm
- DOT export for the NFA, DFA, and minimized DFA
- String matching against the minimized DFA

## Build

**Requirements:**

- `gcc`
- a POSIX-like environment

Build the project with:

```bash
make
```

This produces the `mylexer` executable.

## Usage

```bash
./mylexer <regex> [options]
```

**Options:**

- `-d`, `--dot` Write DOT files for nfa, dfa and minimized dfa
- `-m`, `--match <string>` Test a string against the minimized DFA
- `-h`, `--help` Show the built-in help text

### Visualization

To render the generated DOT files into images, you can use Graphviz:

```bash
./mylexer "(a+b)*abb" --dot
dot -Tpng nfa.dot -o nfa.png
dot -Tpng dfa.dot -o dfa.png
dot -Tpng minimized.dot -o minimized.png
```

## Regex Syntax

**The parser supports these operators:**

- `+` union
- `.` or implicit concatenation 
- `*` Kleene star
- parentheses for grouping

**Use backslashes to escape special characters when needed:**

- `\.` literal dot
- `\+` literal plus
- `\*` literal star
- `\(` literal left parenthesis
- `\)` literal right parenthesis
- `\\` literal backslash
- `\e` epsilon

**Examples:**

- `a+b` matches either `a` or `b`
- `ab*` matches `a` followed by zero or more `b` characters
- `(ab)+c` matches either `ab` or `c`

**Note on Notation:** This project uses mathematical notation where + represents the Union (OR) operator, equivalent to | in modern regex engines.

## Cleanup

```bash
make clean
```

This removes the executable, generated DOT files, and any PNGs created from them.

## Project Layout

- `main.c` command-line interface and DOT export
- `regex.c` regex preprocessing and postfix conversion
- `nfa.c` NFA construction and epsilon-closure logic
- `dfa.c` DFA conversion, minimization, and matching
- `*.h` shared type and function declarations

## Automata Pipeline: `(a+b)*`
The following graphs illustrate the transformation from a non-deterministic model to an optimized deterministic matcher.
| Stage | Automaton | Description |
| :--- | :--- | :--- |
| **NFA** | ![NFA](./examples/nfa.png) | Thompson construction with ε-transitions. |
| **DFA** | ![DFA](./examples/dfa.png) | Result of subset construction |
| **Minimized** | ![Min](./examples/min.png) | The most efficient version with redundant states merged. |