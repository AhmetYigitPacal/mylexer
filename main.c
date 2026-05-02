#include "regex.h"
#include "nfa.h"
#include "dfa.h"
#include <stdio.h>
#include <string.h>
#include <getopt.h>

void nfa_to_dot(NFA* nfa, const char* filename) {
    FILE* file = fopen(filename, "w");
    if(!file) {
        printf("Error opening file %s\n", filename);
        return;
    }

    fprintf(file, "digraph NFA {\n");
    fprintf(file, "  rankdir=LR;\n");
    fprintf(file, "  node [shape=circle];\n");

    fprintf(file, "\n  // Initial state\n");
    fprintf(file, "  start [shape=point];\n");
    fprintf(file, "  start -> %d;\n", nfa->initial);

    fprintf(file, "\n  // Accepting state\n");
    fprintf(file, "  %d [shape=doublecircle];\n", nfa->accepting);

    fprintf(file, "\n  // Transitions\n");
    for(int i = 0; i < nfa->n_states; ++i) {
        list_foreach(node, nfa->transitions[i]) {
            if(node->symbol == EPSILON) {
                fprintf(file, "  %d -> %d [label=\"ε\"];\n", i, node->next_state);
            } else {
                fprintf(file, "  %d -> %d [label=\"%c\"];\n", i, node->next_state, node->symbol);
            }
        }
    }

    fprintf(file, "}\n");
    fclose(file);
}

void dfa_to_dot(DFA* dfa, const char* filename) {
    FILE* file = fopen(filename, "w");
    if(!file) {
        printf("Error opening file %s\n", filename);
        return;
    }

    fprintf(file, "digraph NFA {\n");
    fprintf(file, "  rankdir=LR;\n");
    fprintf(file, "  node [shape=circle];\n");

    fprintf(file, "\n  // Initial state\n");
    fprintf(file, "  start [shape=point];\n");
    fprintf(file, "  start -> %d;\n", dfa->initial);

    fprintf(file, "\n  // Accepting states\n");
    for(int i = 0; i < dfa->n_states; ++i) {
        if(dfa->accepting[i]) {
            fprintf(file, "  %d [shape=doublecircle];\n", i);
        }
    }

    fprintf(file, "\n  // Transitions\n");
    for(int i = 0; i < dfa->n_states; ++i) {
        for(int j = 0; j < ALPABET_SIZE; ++j) {
            int next_state = dfa->transitions[i][j];
            if(next_state != -1) {
                fprintf(file, "  %d -> %d [label=\"%c\"];\n", i, next_state, j);
            }
        }
    }

    fprintf(file, "}\n");
    fclose(file);
}

void print_help(const char* prog_name) {
    printf("Usage: %s <regex> [options]\n", prog_name);
    printf("\n");
    printf("Options:\n");
    printf("  -d, --dot            Write DOT files for the NFA, DFA, and minimized DFA\n");
    printf("  -m, --match <string> Test <string> against the minimized DFA\n");
    printf("  -h, --help           Show this help message\n");
    printf("\n");
    printf("Arguments:\n");
    printf("  <regex>              Regular expression to compile into an automaton\n");
}

int main(int argc, char** argv) {
    int match = 0;
    char* test_string;
    int create_dot = 0;
    static struct option long_options[] = {
        {"dot", no_argument, 0, 'd'},
        {"match", required_argument, 0, 'm'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };

    int opt;
    while((opt = getopt_long(argc, argv, "dm:h", long_options, NULL)) != -1) {
        switch(opt) {
        case 'd':
            create_dot = 1;
            break;
        case 'm':
            match = 1;
            test_string = optarg;
            break;
        case 'h':
            print_help(argv[0]);
            return 0;
        default:
            print_help(argv[0]);
            return 1;
        }
    }

    if(optind >= argc) {
        print_help(argv[0]);
        return 1;
    }

    const char* regex = argv[optind];

    // Preprocess and convert to postfix
    int preprocessed[256];
    preprocess(regex, preprocessed);

    int postfix[256];
    to_postfix(preprocessed, postfix);

    // Build NFA, convert to DFA, minimize DFA
    NFA nfa = postfix_to_nfa(postfix);
    printf("NFA created with %d states\n", nfa.n_states);

    DFA dfa = dfa_from_nfa(&nfa);
    printf("DFA created with %d states\n", dfa.n_states);

    DFA minimized = dfa_minimize(&dfa);
    printf("Minimized the DFA to %d states\n", minimized.n_states);

    // Create DOT files
    if(create_dot) {
        nfa_to_dot(&nfa, "nfa.dot");
        dfa_to_dot(&dfa, "dfa.dot");
        dfa_to_dot(&minimized, "min.dot");
        printf("DOT files created: nfa.dot, dfa.dot, min.dot\n");
    }

    // Match string
    if(match) {
        int m = dfa_match(&minimized, test_string);
        printf("\nFor regex '%s' testing input: '%s' - %s\n", regex, test_string, m ? "MATCH" : "NO MATCH");
    }

    // If no options were provided, print a message about how to use the program
    if(!create_dot && !match) {
        printf("\nRegex '%s' compiled successfully. Use -d to create DOT files or -m <string> to test a string.\n", regex);
    }
    
    // Cleanup
    nfa_destroy(&nfa);
    dfa_destroy(&dfa);
    dfa_destroy(&minimized);
    return 0;
}
