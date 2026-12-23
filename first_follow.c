/* Expose the POSIX strtok_r tokenizer used below on C library implementations. */
#define _POSIX_C_SOURCE 200809L
/*
 * FIRST and FOLLOW computation for a context-free grammar.
 *
 * Input format and examples are documented in README.md. Symbols are
 * whitespace-separated, alternatives use |, and epsilon is written as the
 * word "epsilon". This program uses only standard C library facilities.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* #define creates compile-time constants for the fixed-size storage limits. */
#define MAX_CASES 20
#define MAX_NONTERMINALS 40
#define MAX_SYMBOLS 100
#define MAX_PRODUCTIONS 120
#define MAX_RHS 40
#define LINE_SIZE 2048
#define SYMBOL_SIZE 64
#define EPSILON "epsilon"
#define END_MARKER "$"

/* A struct groups related fields into one value; each RHS stores symbol IDs. */
typedef struct {
    int lhs;
    int rhs[MAX_RHS];
    int rhs_length;
} Production;

/* Grammar is the complete working data for one input test case. */
typedef struct {
    char names[MAX_SYMBOLS][SYMBOL_SIZE];
    int symbol_count;
    int nonterminals[MAX_NONTERMINALS];
    int nonterminal_count;
    Production productions[MAX_PRODUCTIONS];
    int production_count;
    int start;
} Grammar;

static void trim(char *text) {
    /* strlen returns the current string length; size_t is its unsigned type. */
    size_t length = strlen(text);
    /* The post-decrement shortens the index before writing the string terminator. */
    while (length > 0 && isspace((unsigned char)text[length - 1]))
        text[--length] = '\0';
    size_t first = 0;
    while (text[first] && isspace((unsigned char)text[first]))
        first++;
    /* A char pointer can be offset to move the remaining text over the prefix. */
    if (first > 0)
        memmove(text, text + first, strlen(text + first) + 1);
}

/* Read a meaningful line, skipping blank lines and # comments. */
static int read_line(FILE *input, char *line, size_t capacity) {
    /* fgets returns NULL at EOF/error; using it as a condition ends the loop. */
    while (fgets(line, (int)capacity, input)) {
        trim(line);
        if (line[0] != '\0' && line[0] != '#')
            return 1;
    }
    return 0;
}

/* Return an existing symbol index, or register the name in the grammar. */
static int symbol_id(Grammar *grammar, const char *name) {
    /* Arrays use integer indexes here so productions can store compact IDs. */
    for (int i = 0; i < grammar->symbol_count; i++)
        if (strcmp(grammar->names[i], name) == 0)
            return i;
    if (grammar->symbol_count >= MAX_SYMBOLS || strlen(name) >= SYMBOL_SIZE)
        return -1;
    /* ++ returns the old count, then advances it for the next new symbol. */
    int id = grammar->symbol_count++;
    strcpy(grammar->names[id], name);
    return id;
}

static int is_nonterminal(const Grammar *grammar, int symbol) {
    for (int i = 0; i < grammar->nonterminal_count; i++)
        if (grammar->nonterminals[i] == symbol)
            return 1;
    return 0;
}

/* Parse one production line, splitting alternatives into separate records. */
static int parse_production(Grammar *grammar, char *line) {
    /* strstr returns a pointer into line; NULL means the required arrow is absent. */
    char *arrow = strstr(line, "->");
    if (!arrow)
        return 0;
    /* Replace the arrow's first character with NUL to split LHS from RHS in place. */
    *arrow = '\0';
    trim(line);
    char lhs_name[SYMBOL_SIZE];
    if (sscanf(line, "%63s", lhs_name) != 1 || strchr(line, ' '))
        return 0;
    int lhs = symbol_id(grammar, lhs_name);
    if (lhs < 0)
        return 0;
    if (!is_nonterminal(grammar, lhs)) {
        if (grammar->nonterminal_count >= MAX_NONTERMINALS)
            return 0;
        grammar->nonterminals[grammar->nonterminal_count++] = lhs;
    }

    char *alternative = arrow + 2;
    /* strtok_r edits delimiters to NUL and uses save_alt to resume each alternative. */
    char *save_alt = NULL;
    for (char *part = strtok_r(alternative, "|", &save_alt); part;
         part = strtok_r(NULL, "|", &save_alt)) {
        trim(part);
        if (grammar->production_count >= MAX_PRODUCTIONS)
            return 0;
        Production *production = &grammar->productions[grammar->production_count];
        production->lhs = lhs;
        production->rhs_length = 0;
        /* A second tokenizer state splits this alternative into whitespace tokens. */
        char *save_token = NULL;
        for (char *token = strtok_r(part, " \t\r\n", &save_token); token;
             token = strtok_r(NULL, " \t\r\n", &save_token)) {
            if (production->rhs_length >= MAX_RHS)
                return 0;
            int id = symbol_id(grammar, token);
            if (id < 0)
                return 0;
            production->rhs[production->rhs_length++] = id;
        }
        if (production->rhs_length == 0)
            return 0;
        /* epsilon is valid only as a complete RHS, never beside another symbol. */
        for (int pos = 0; pos < production->rhs_length; pos++)
            if (strcmp(grammar->names[production->rhs[pos]], EPSILON) == 0 &&
                production->rhs_length != 1)
                return 0;
        grammar->production_count++;
    }
    return 1;
}

/* These 2D arrays are set tables: row = nonterminal, column = symbol ID. */
static int first[MAX_NONTERMINALS][MAX_SYMBOLS];
static int follow[MAX_NONTERMINALS][MAX_SYMBOLS];

static int nt_row(const Grammar *grammar, int symbol) {
    /* Return the matching row, or -1 when symbol is a terminal. */
    for (int i = 0; i < grammar->nonterminal_count; i++)
        if (grammar->nonterminals[i] == symbol)
            return i;
    return -1;
}

/* Print a set alphabetically, with epsilon and $ at the end. */
static void print_set(const Grammar *grammar, const int set[MAX_SYMBOLS]) {
    int has_member = 0;
    for (int symbol = 0; symbol < grammar->symbol_count; symbol++)
        has_member |= set[symbol];
    if (!has_member) {
        printf("{ }\n");
        return;
    }
    int first_item = 1;
    printf("{ ");
    /* Print ordinary symbols alphabetically, followed by epsilon and $. */
    /* Three passes order normal symbols, epsilon, then the end marker. */
    for (int pass = 0; pass < 3; pass++) {
        int last = -1;
        while (1) {
            int next = -1;
            for (int symbol = 0; symbol < grammar->symbol_count; symbol++) {
                /* ?: is the conditional operator: choose the special sort group. */
                int special = strcmp(grammar->names[symbol], EPSILON) == 0 ? 1 :
                              strcmp(grammar->names[symbol], END_MARKER) == 0 ? 2 : 0;
                if (!set[symbol] || special != pass)
                    continue;
                if (pass > 0) {
                    next = symbol;
                    break;
                }
                if ((last < 0 || strcmp(grammar->names[symbol], grammar->names[last]) > 0) &&
                    (next < 0 || strcmp(grammar->names[symbol], grammar->names[next]) < 0))
                    next = symbol;
            }
            if (next < 0)
                break;
            if (!first_item)
                printf(", ");
            printf("%s", grammar->names[next]);
            first_item = 0;
            if (pass > 0)
                break;
            last = next;
        }
    }
    printf(" }\n");
}

static void print_additions(const char *label, const Grammar *grammar,
                            int added[MAX_NONTERMINALS][MAX_SYMBOLS]) {
    /* The matrix parameter decays to a pointer to rows; inspect each row in turn. */
    for (int row = 0; row < grammar->nonterminal_count; row++) {
        int any = 0;
        for (int symbol = 0; symbol < grammar->symbol_count; symbol++)
            any |= added[row][symbol]; /* |= accumulates a Boolean OR in any. */
        if (!any)
            continue;
        printf("    %s(%s) adds", label, grammar->names[grammar->nonterminals[row]]);
        int first_item = 1;
        for (int symbol = 0; symbol < grammar->symbol_count; symbol++) {
            if (added[row][symbol]) {
                printf("%s%s", first_item ? " " : ", ", grammar->names[symbol]);
                first_item = 0;
            }
        }
        printf("\n");
    }
}

static void print_table(const char *title, const Grammar *grammar,
                        int table[MAX_NONTERMINALS][MAX_SYMBOLS]) {
    printf("  %s sets:\n", title);
    for (int row = 0; row < grammar->nonterminal_count; row++) {
        int symbol = grammar->nonterminals[row];
        printf("    %s: ", grammar->names[symbol]);
        print_set(grammar, table[row]);
    }
}

/* Add a set member once, tracking whether this iteration made progress. */
static int add_member(int row, int symbol, int table[MAX_NONTERMINALS][MAX_SYMBOLS]) {
    /* Return 0 if already present, 1 after adding it for the first time. */
    if (table[row][symbol])
        return 0;
    table[row][symbol] = 1;
    return 1;
}

/* Compute FIRST by repeatedly applying the left-to-right nullable-prefix rule. */
static void compute_first(const Grammar *grammar) {
    memset(first, 0, sizeof(first));
    int epsilon = symbol_id((Grammar *)grammar, EPSILON);
    int changed;
    int iteration = 0;
    /* do-while guarantees at least one round; repeat while any set grew. */
    do {
        changed = 0;
        /* Nested braces initialize every cell in this local Boolean matrix to 0. */
        int added[MAX_NONTERMINALS][MAX_SYMBOLS] = {{0}};
        iteration++;
        for (int p = 0; p < grammar->production_count; p++) {
            const Production *production = &grammar->productions[p];
            int row = nt_row(grammar, production->lhs);
            if (production->rhs_length == 1 && production->rhs[0] == epsilon) {
                if (add_member(row, epsilon, first)) {
                    added[row][epsilon] = 1;
                    changed = 1;
                }
                continue;
            }
            /* Walk the RHS until a terminal/non-nullable symbol stops the prefix. */
            int nullable_prefix = 1;
            for (int pos = 0; pos < production->rhs_length; pos++) {
                int symbol = production->rhs[pos];
                int source_row = nt_row(grammar, symbol);
                if (source_row < 0) {
                    if (add_member(row, symbol, first)) {
                        added[row][symbol] = 1;
                        changed = 1;
                    }
                    nullable_prefix = 0;
                    break;
                }
                /* Copy the source nonterminal's FIRST members except epsilon. */
                for (int item = 0; item < grammar->symbol_count; item++) {
                    if (item != epsilon && first[source_row][item] &&
                        add_member(row, item, first)) {
                        added[row][item] = 1;
                        changed = 1;
                    }
                }
                if (!first[source_row][epsilon]) {
                    nullable_prefix = 0;
                    break;
                }
            }
            if (nullable_prefix && add_member(row, epsilon, first)) {
                added[row][epsilon] = 1;
                changed = 1;
            }
        }
        printf("  FIRST iteration %d:\n", iteration);
        if (changed) {
            print_additions("FIRST", grammar, added);
        } else {
            printf("    No additions; FIRST has converged.\n");
        }
        print_table("FIRST", grammar, first);
    } while (changed);
}

/* Compute FOLLOW from FIRST of each suffix and FOLLOW(lhs) when nullable. */
static void compute_follow(const Grammar *grammar) {
    memset(follow, 0, sizeof(follow));
    int end = symbol_id((Grammar *)grammar, END_MARKER);
    /* FOLLOW(start) always contains the end-of-input marker. */
    add_member(nt_row(grammar, grammar->start), end, follow);
    int epsilon = symbol_id((Grammar *)grammar, EPSILON);
    int changed;
    int iteration = 0;
    do {
        changed = 0;
        int added[MAX_NONTERMINALS][MAX_SYMBOLS] = {{0}};
        iteration++;
        for (int p = 0; p < grammar->production_count; p++) {
            const Production *production = &grammar->productions[p];
            int lhs_row = nt_row(grammar, production->lhs);
            for (int pos = 0; pos < production->rhs_length; pos++) {
                int symbol = production->rhs[pos];
                int target_row = nt_row(grammar, symbol);
                if (target_row < 0)
                    continue;
                /* Scan symbols after this occurrence to apply FIRST(suffix). */
                int nullable_suffix = 1;
                for (int next = pos + 1; next < production->rhs_length; next++) {
                    int suffix_symbol = production->rhs[next];
                    int suffix_row = nt_row(grammar, suffix_symbol);
                    if (suffix_row < 0) {
                        if (add_member(target_row, suffix_symbol, follow)) {
                            added[target_row][suffix_symbol] = 1;
                            changed = 1;
                        }
                        nullable_suffix = 0;
                        break;
                    }
                    for (int item = 0; item < grammar->symbol_count; item++) {
                        if (item != epsilon && first[suffix_row][item] &&
                            add_member(target_row, item, follow)) {
                            added[target_row][item] = 1;
                            changed = 1;
                        }
                    }
                    if (!first[suffix_row][epsilon]) {
                        nullable_suffix = 0;
                        break;
                    }
                }
                /* Empty/nullable suffix means FOLLOW(lhs) also flows to this symbol. */
                if (nullable_suffix) {
                    for (int item = 0; item < grammar->symbol_count; item++) {
                        if (follow[lhs_row][item] && add_member(target_row, item, follow)) {
                            added[target_row][item] = 1;
                            changed = 1;
                        }
                    }
                }
            }
        }
        printf("  FOLLOW iteration %d:\n", iteration);
        if (changed) {
            print_additions("FOLLOW", grammar, added);
        } else {
            printf("    No additions; FOLLOW has converged.\n");
        }
        print_table("FOLLOW", grammar, follow);
    } while (changed);
}

static int load_grammar(FILE *input, Grammar *grammar, int case_number) {
    char line[LINE_SIZE];
    memset(grammar, 0, sizeof(*grammar));
    if (!read_line(input, line, sizeof(line))) {
        fprintf(stderr, "Error: test case %d is missing its start symbol.\n", case_number);
        return 0;
    }
    char start_name[SYMBOL_SIZE], extra[SYMBOL_SIZE];
    /* sscanf's width limits prevent either token from overrunning its buffer. */
    if (sscanf(line, "%63s %63s", start_name, extra) != 1) {
        fprintf(stderr, "Error: test case %d start symbol must be one token.\n", case_number);
        return 0;
    }
    if (!read_line(input, line, sizeof(line))) {
        fprintf(stderr, "Error: test case %d is missing its production count.\n", case_number);
        return 0;
    }
    /* atoi converts the text count to an integer; invalid text becomes zero. */
    int production_lines = atoi(line);
    if (production_lines < 1) {
        fprintf(stderr, "Error: test case %d production count must be positive.\n", case_number);
        return 0;
    }
    grammar->start = symbol_id(grammar, start_name);
    for (int i = 0; i < production_lines; i++) {
        if (!read_line(input, line, sizeof(line)) || !parse_production(grammar, line)) {
            fprintf(stderr, "Error: invalid or missing production in test case %d.\n", case_number);
            return 0;
        }
    }
    if (!is_nonterminal(grammar, grammar->start)) {
        fprintf(stderr, "Error: start symbol has no production in test case %d.\n", case_number);
        return 0;
    }
    if (symbol_id(grammar, EPSILON) < 0 || symbol_id(grammar, END_MARKER) < 0) {
        fprintf(stderr, "Error: too many distinct symbols in test case %d.\n", case_number);
        return 0;
    }
    return 1;
}

static void print_grammar(const Grammar *grammar) {
    printf("Grammar:\n");
    for (int p = 0; p < grammar->production_count; p++) {
        const Production *production = &grammar->productions[p];
        printf("  %s ->", grammar->names[production->lhs]);
        for (int pos = 0; pos < production->rhs_length; pos++)
            printf(" %s", grammar->names[production->rhs[pos]]);
        printf("\n");
    }
}

int main(int argc, char **argv) {
    /* argc counts command-line words; argv[0] is the program name. */
    if (argc > 2) {
        fprintf(stderr, "Usage: %s [input-file]\n", argv[0]);
        return 2;
    }
    /* stdin is the default stream, so the program also supports shell piping. */
    FILE *input = stdin;
    if (argc == 2) {
        input = fopen(argv[1], "r"); /* "r" opens an existing file for reading. */
        if (!input) {
            perror("Error opening input file");
            return 1;
        }
    }
    char line[LINE_SIZE];
    if (!read_line(input, line, sizeof(line))) {
        fprintf(stderr, "Error: input is empty.\n");
        if (input != stdin) fclose(input);
        return 1;
    }
    int case_count = atoi(line);
    if (case_count < 1 || case_count > MAX_CASES) {
        fprintf(stderr, "Error: test case count must be between 1 and %d.\n", MAX_CASES);
        if (input != stdin) fclose(input);
        return 1;
    }
    printf("FIRST and FOLLOW computation: %d test case(s)\n", case_count);
    /* The for loop processes cases numbered 1 through the declared case count. */
    for (int case_number = 1; case_number <= case_count; case_number++) {
        Grammar grammar;
        if (!load_grammar(input, &grammar, case_number)) {
            if (input != stdin) fclose(input);
            return 1;
        }
        printf("\n========================================================================\n");
        printf("TEST CASE %d\n", case_number);
        printf("========================================================================\n");
        printf("Start symbol: %s\n", grammar.names[grammar.start]);
        print_grammar(&grammar);
        printf("\nFIRST computation (rounds continue until a round adds nothing):\n");
        compute_first(&grammar);
        printf("\nFOLLOW computation (rounds continue until a round adds nothing):\n");
        compute_follow(&grammar);
        printf("\nFinal result:\n");
        print_table("FIRST", &grammar, first);
        print_table("FOLLOW", &grammar, follow);
    }
    if (input != stdin) fclose(input);
    return 0;
}
