#ifndef DFA_H
#define DFA_H

#define NO_TRANSITION -1
#define MAX_STATES 256
#define ALPABET_SIZE 256

#include "nfa.h"

typedef struct {
    int n_states;
    int** transitions;
    int initial;
    int* accepting; // accepting if accepting[state] == 1
} DFA;

DFA dfa_create(int n_states);
void dfa_destroy(DFA* dfa);

void dfa_add_transition(DFA* dfa, int from, int to, char symbol);
int dfa_get_transition(DFA* dfa, int current_state, char symbol);

#define FNV_OFFSET 21661362612u
#define FNV_PRIME 16777619u

typedef struct Bucket {
    int* nfa_subset;
    int dfa_state;
    struct Bucket* next;
} Bucket;

#define TABLE_SIZE 1024

void destroy_hashtable();

unsigned long hash_subset(int* nfa_subset, int n_states);
int get_dfa_state(int* nfa_subset, int n_states);
int* get_nfa_subset(int dfa_state);

typedef struct {
    int from;
    int to;
    char symbol;
} Transition;

DFA dfa_from_nfa(NFA* nfa);
DFA dfa_minimize(DFA* dfa);

int dfa_match(DFA* dfa, const char* input);

#endif // DFA_H