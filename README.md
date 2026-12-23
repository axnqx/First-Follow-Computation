# FIRST and FOLLOW Computation

This project computes the FIRST and FOLLOW sets of context-free grammars and
prints every iteration so the result can be followed by hand. The program is
written in standard C and uses the C standard library.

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
    S: { }
    A: { a, epsilon }
  FIRST iteration 2:
    FIRST(S) adds b, a
  FIRST sets:
    S: { a, b }
    A: { a, epsilon }
  FIRST iteration 3:
    No additions; FIRST has converged.
  FIRST sets:
    S: { a, b }
    A: { a, epsilon }

FOLLOW computation (rounds continue until a round adds nothing):
  FOLLOW iteration 1:
    FOLLOW(A) adds b
  FOLLOW sets:
    S: { $ }
    A: { b }
  FOLLOW iteration 2:
    No additions; FOLLOW has converged.
  FOLLOW sets:
    S: { $ }
    A: { b }

Final result:
  FIRST sets:
    S: { a, b }
    A: { a, epsilon }
  FOLLOW sets:
    S: { $ }
    A: { b }
```

The complete output for all five checked-in cases is in
[output.txt](output.txt).

## Discussion of the code

- `read_line` skips blank lines and comments; `trim` removes surrounding
  whitespace. `symbol_id` assigns each distinct grammar symbol an integer ID.
- `load_grammar` reads the start symbol and production count. `parse_production`
  splits each production's alternatives and stores each as a separate rule.
  Symbols on a production's left side are the nonterminals; other symbols are
  terminals.
- The `first` and `follow` tables store set membership as Boolean values.
  `nt_row` maps a nonterminal's symbol ID to its row in those tables.
- `compute_first` repeatedly applies the FIRST rules. For each right side, it
  adds FIRST of symbols from left to right, skips `epsilon` while continuing
  through nullable symbols, and adds `epsilon` only when the full right side
  can be empty.
- `compute_follow` starts with `$` in FOLLOW(start). For each nonterminal on a
  right side, it adds FIRST of the remaining suffix without `epsilon`; if that
  suffix is empty or nullable, it also adds FOLLOW of the production's left
  side. Repeated rounds handle dependencies and cycles until no set changes.
- `print_set`, `print_additions`, `print_table`, and `print_grammar` format the
  intermediate trace and final result. `main` opens the optional input file,
  processes every case, and reports input errors.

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
