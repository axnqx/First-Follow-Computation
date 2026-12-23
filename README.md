# FIRST and FOLLOW Computation

This project computes the FIRST and FOLLOW sets of context-free grammars and
prints every iteration so the result can be followed by hand. The program uses
only Python 3's standard library.

## Problem statement

Given one or more context-free grammars, compute FIRST(X) for each nonterminal
X and FOLLOW(X) for each nonterminal X. FIRST contains the terminals that can
begin strings derived from X, and contains `epsilon` when X can derive the
empty string. FOLLOW contains the terminals that can appear immediately after
X in a sentential form; `$` marks the end of the input and belongs to the
FOLLOW set of the start symbol.

## Program

Compile the C program and run it with a file path:

```text
cc -std=c11 -Wall -Wextra -pedantic first_follow.c -o first_follow
./first_follow input.txt
```

Or provide input through standard input:

```text
./first_follow < input.txt
```

The program prints a grammar summary, every FIRST and FOLLOW iteration, the
newly added set members and the complete set table after each iteration, then
the final sets. A final iteration with no additions demonstrates convergence.

## Input format

The input is UTF-8 plain text. Blank lines and lines whose first non-space
character is `#` are ignored.

1. First line: number of test cases.
2. For each case: start symbol on its own line.
3. Number of production lines for that case.
4. That many production lines, each using `LHS -> RHS`.

Use spaces between grammar symbols. `|` separates alternatives on the same
production line. Write `epsilon` by itself for an empty production. Every
nonterminal must occur as a left-hand side somewhere; all other symbols are
treated as terminals. The start symbol must have at least one production.

### Input example

```text
1
S
3
S -> A b
A -> a
A -> epsilon
```

The checked-in [input.txt](input.txt) includes five cases: the standard
expression grammar, a nullable prefix, a nullable chain, mutually independent
nullable recursive tails, and a nullable suffix chain.

## Output format

For each test case the report includes:

- The start symbol and normalized production list.
- FIRST rounds in order. Each round lists new members by nonterminal and then
  prints all current FIRST sets. The no-addition round marks convergence.
- FOLLOW rounds in order. Each round lists newly added members by nonterminal
  and then prints all current FOLLOW sets. The no-addition round marks
  convergence.
- A final FIRST and FOLLOW summary.

### Example output

For the input example above, the report is:

```text
FIRST and FOLLOW computation: 1 test case(s)

========================================================================
TEST CASE 1
========================================================================
Start symbol: S
Grammar:
  S -> A b
  A -> a
  A -> epsilon

FIRST computation (rounds continue until a round adds nothing):
  FIRST iteration 1:
    FIRST(A) adds a, epsilon
  FIRST sets:
    A: { a, epsilon }
    S: { }
  FIRST iteration 2:
    FIRST(S) adds b, a
  FIRST sets:
    A: { a, epsilon }
    S: { a, b }
  FIRST iteration 3:
    No additions; FIRST has converged.
  FIRST sets:
    A: { a, epsilon }
    S: { a, b }

FOLLOW computation (rounds continue until a round adds nothing):
  FOLLOW iteration 1:
    FOLLOW(A) adds b
  FOLLOW sets:
    A: { b }
    S: { $ }
  FOLLOW iteration 2:
    No additions; FOLLOW has converged.
  FOLLOW sets:
    A: { b }
    S: { $ }

Final result:
  FIRST sets:
    A: { a, epsilon }
    S: { a, b }
  FOLLOW sets:
    A: { b }
    S: { $ }
```

The complete output for all five checked-in cases is in
[output.txt](output.txt).

## Discussion of the code

- `parse_input` removes comments and blank lines, reads each case, expands
  alternatives into separate productions, and reports malformed input with a
  useful message.
- `classify_symbols` identifies nonterminals from the set of production
  left-hand sides. Any other right-hand symbol is a terminal.
- `compute_first` applies the FIRST rules until no set changes. For a sequence
  on a right-hand side, it adds FIRST of each symbol from left to right, skips
  `epsilon` while continuing through nullable symbols, and adds `epsilon` only
  when the whole sequence is nullable.
- `compute_follow` starts with `$` in FOLLOW(start). For each nonterminal on a
  right-hand side, it adds FIRST of the suffix without `epsilon`; if the suffix
  is empty or nullable, it also adds FOLLOW of the production's left side.
  Repeated rounds handle dependencies and cycles until no set changes.
- `ordered`, `show_set`, and `print_table` make set output stable and readable.
- `run` coordinates the cases and prints the trace. `main` handles file or
  standard-input use and reports input/file errors.

## Test cases included

1. Expression grammar with recursive `E'` and `T'` and explicit epsilon.
2. Nullable `A` before terminal `b`; checks that FIRST continues past epsilon.
3. A nullable chain `S -> A -> B`; checks epsilon propagation across rounds.
4. Two independent recursive tails with epsilon; checks suffix and end-marker
   FOLLOW propagation.
5. Nullable `A` and nullable `C` around `B`; checks FOLLOW transfer through a
   nullable suffix chain.

## Assignment submission archive

The assignment screenshot asks for one ZIP named
`Name_btech_roll_Assignment5.zip` (the screenshot's example says Assignment1).
Replace `Name` and `roll` with your details, then include `first_follow.c`,
`input.txt`, `output.txt`, and this README. Those personal naming details were
not provided, so no guessed student-specific ZIP is included in the repo.
