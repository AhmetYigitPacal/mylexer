#ifndef NFA_H
#define NFA_H

#define EPSILON '\0'
#define MAX_STATES 256

typedef struct TransitionNode {
    char symbol;
    int next_state;
    struct TransitionNode* next;
} TransitionNode;

TransitionNode* transition_node_create(char symbol, int next_state);
void free_list(TransitionNode* head);

#define list_foreach(node, list) \
    for(TransitionNode* node = list; node != NULL; node = node->next)

typedef struct {
    int n_states;
    TransitionNode** transitions; // Array of transition lists for each state 
    int initial;
    int accepting; // Assume 1 accepting state
} NFA;

NFA nfa_create(int n_states);
void nfa_destroy(NFA* nfa);

void nfa_add_transition(NFA* nfa, int from, int to, char symbol);

NFA nfa_union(NFA* r, NFA* s);
NFA nfa_concat(NFA* r, NFA* s);
NFA nfa_kleene_star(NFA* s);

void epsilon_closure(NFA* nfa, int state, int* closure);
void epsilon_closure_set(NFA* nfa, int* states, int* closure);

#endif // NFA_H