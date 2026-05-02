#include "nfa.h"
#include <stdio.h>
#include <stdlib.h>

TransitionNode* transition_node_create(char symbol, int next_state) {
    TransitionNode* node = (TransitionNode*)malloc(sizeof(TransitionNode));
    node->symbol = symbol;
    node->next_state = next_state;
    node->next = NULL;
    return node;
}

void free_list(TransitionNode* head) {
    while(head) {
        TransitionNode* temp = head;
        head = head->next;
        free(temp);
    }
}

NFA nfa_create(int n_states) {
    if(n_states > MAX_STATES) {
        perror("Trying to create NFA with too many states");
        exit(EXIT_FAILURE);
    }

    TransitionNode** transitions = (TransitionNode**)malloc(n_states * sizeof(TransitionNode*));
    for (int i = 0; i < n_states; i++) transitions[i] = NULL;

    return (NFA){
        .n_states = n_states,
        .transitions = transitions,
        .initial = 0,
        .accepting = 0
    };
}

void nfa_destroy(NFA* nfa) {
    for(int i = 0; i < nfa->n_states; i++) {
        free_list(nfa->transitions[i]);
    }
    free(nfa->transitions);
}

void nfa_add_transition(NFA* nfa, int from, int to, char symbol) {
    TransitionNode* new_node = transition_node_create(symbol, to);
    new_node->next = nfa->transitions[from];
    nfa->transitions[from] = new_node;
}

NFA nfa_union(NFA* r, NFA* s) {
    int n = r->n_states + s->n_states + 2;
    NFA result = nfa_create(n);

    for(int i = 0; i < r->n_states; ++i) {
        list_foreach(node, r->transitions[i]) {
            nfa_add_transition(&result, i, node->next_state, node->symbol);
        }
    }

    for(int i = 0; i < s->n_states; ++i) {
        list_foreach(node, s->transitions[i]) {
            int from = i + r->n_states;
            int to = node->next_state + r->n_states;
            nfa_add_transition(&result, from, to, node->symbol);
        }
    }

    int initial = n - 2;
    int accepting = n - 1;

    int r_initial = r->initial;
    int r_accepting = r->accepting;

    int s_initial = s->initial + r->n_states;
    int s_accepting = s->accepting + r->n_states;

    result.initial = initial;
    result.accepting = accepting;

    nfa_add_transition(&result, initial, r_initial, EPSILON);
    nfa_add_transition(&result, initial, s_initial, EPSILON);
    nfa_add_transition(&result, r_accepting, accepting, EPSILON);
    nfa_add_transition(&result, s_accepting, accepting, EPSILON);

    return result;
}

NFA nfa_concat(NFA* r, NFA* s) {
    int n = r->n_states + s->n_states;
    NFA result = nfa_create(n);

    for(int i = 0; i < r->n_states; ++i) {
        list_foreach(node, r->transitions[i]) {
            nfa_add_transition(&result, i, node->next_state, node->symbol);
        }
    }

    for(int i = 0; i < s->n_states; ++i) {
        list_foreach(node, s->transitions[i]) {
            int from = i + r->n_states;
            int to = node->next_state + r->n_states;
            nfa_add_transition(&result, from, to, node->symbol);
        }
    }

    int r_initial = r->initial;
    int r_accepting = r->accepting;

    int s_initial = s->initial + r->n_states;
    int s_accepting = s->accepting + r->n_states;

    result.initial = r_initial;
    result.accepting = s_accepting;

    nfa_add_transition(&result, r_accepting, s_initial, EPSILON);

    return result;
}

NFA nfa_kleene_star(NFA* r) {
    int n = r->n_states + 2;
    NFA result = nfa_create(n);

    for(int i = 0; i < r->n_states; ++i) {
        list_foreach(node, r->transitions[i]) {
            nfa_add_transition(&result, i, node->next_state, node->symbol);
        }
    }

    int initial = n - 2;
    int accepting = n - 1;

    result.initial = initial;
    result.accepting = accepting;

    nfa_add_transition(&result, initial, r->initial, EPSILON);
    nfa_add_transition(&result, r->accepting, accepting, EPSILON);
    nfa_add_transition(&result, initial, accepting, EPSILON);
    nfa_add_transition(&result, r->accepting, r->initial, EPSILON);

    return result;
}

void epsilon_closure(NFA* nfa, int state, int* closure) {
    closure[state] = 1;

    int stack[MAX_STATES];
    int top = -1;
    stack[++top] = state;

    while(top >= 0) {
        int u = stack[top--];
        closure[u] = 1;

        list_foreach(node, nfa->transitions[u]) {
            int v = node->next_state;
            if(node->symbol == EPSILON && !closure[v]) {
                stack[++top] = v;
            }
        }
    }
}

void epsilon_closure_set(NFA* nfa, int* states, int* closure) {
    for(int i = 0; i < nfa->n_states; i++) {
        if(states[i]) {
            epsilon_closure(nfa, i, closure);
        }
    }
}
