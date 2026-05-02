#include "dfa.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

Bucket* hash_table[TABLE_SIZE];
int next_dfa_state = 0;

DFA dfa_create(int n_states) {
    if(n_states > MAX_STATES) {
        perror("Trying to create DFA with too many states");
        exit(EXIT_FAILURE);
    }

    int** transitions = (int**)malloc(n_states * sizeof(int*));
    for(int i = 0; i < n_states; ++i) {
        transitions[i] = (int*)malloc(ALPABET_SIZE * sizeof(int));
        for(int j = 0; j < ALPABET_SIZE; ++j) {
            transitions[i][j] = NO_TRANSITION;
        }
    }

    int* accepting = (int*)calloc(n_states, sizeof(int));

    return (DFA){
        .n_states = n_states,
        .transitions = transitions,
        .initial = 0,
        .accepting = accepting
    };
}

void dfa_destroy(DFA* dfa) {
    for(int i = 0; i < dfa->n_states; ++i) {
        free(dfa->transitions[i]);
    }
    free(dfa->transitions);
    free(dfa->accepting);
}

void dfa_add_transition(DFA* dfa, int from, int to, char symbol) {
    dfa->transitions[from][(unsigned char)symbol] = to;
}

int dfa_get_transition(DFA* dfa, int current_state, char symbol) {
    return dfa->transitions[current_state][(unsigned char)symbol];
}

void destroy_hashtable() {
    for(int i = 0; i < TABLE_SIZE; ++i) {
        Bucket* bucket = hash_table[i];
        while(bucket) {
            Bucket* temp = bucket;
            bucket = bucket->next;
            free(temp->nfa_subset);
            free(temp);
        }
    }
}

unsigned long hash_subset(int* nfa_subset, int n_states) {
    unsigned long hash = FNV_OFFSET;

    for (int i = 0; i < n_states; i++) {
        // We XOR the hash with the current byte, then multiply by the prime
        hash ^= (unsigned long)nfa_subset[i];
        hash *= FNV_PRIME;
    }

    return hash;
}

int get_dfa_state(int* nfa_subset, int n_states) {
    unsigned long hash = hash_subset(nfa_subset, n_states);
    int index = hash % TABLE_SIZE;

    Bucket* bucket = hash_table[index];
    while(bucket) {
        if(memcmp(bucket->nfa_subset, nfa_subset, n_states * sizeof(int)) == 0) {
            return bucket->dfa_state;
        }
        bucket = bucket->next;
    }

    // Not found, create new DFA state
    int dfa_state = next_dfa_state++;

    Bucket* new_bucket = (Bucket*)malloc(sizeof(Bucket));
    new_bucket->nfa_subset = (int*)malloc(n_states * sizeof(int));
    memcpy(new_bucket->nfa_subset, nfa_subset, n_states * sizeof(int));
    new_bucket->dfa_state = dfa_state;
    new_bucket->next = hash_table[index];
    hash_table[index] = new_bucket;

    return dfa_state;
}

int* get_nfa_subset(int dfa_state) {
    for(int i = 0; i < TABLE_SIZE; ++i) {
        Bucket* bucket = hash_table[i];
        while(bucket) {
            if(bucket->dfa_state == dfa_state) {
                return bucket->nfa_subset;
            }
            bucket = bucket->next;
        }
    }
    return NULL; // Not found
}

DFA dfa_from_nfa(NFA* nfa) {
    int queue[MAX_STATES];
    int tail = 0, head = 0;

    int enqueued[MAX_STATES] = {0};
    int e_closure[MAX_STATES] = {0};

    // Transitions
    Transition* temp_table = (Transition*)malloc(MAX_STATES * ALPABET_SIZE * sizeof(Transition));
    int transition_count = 0;

    // Take epsilon closure of initial state and add to queue
    memset(e_closure, 0, sizeof(e_closure));
    epsilon_closure(nfa, nfa->initial, e_closure);

    int initial_dfa_state = get_dfa_state(e_closure, nfa->n_states);
    queue[tail++] = initial_dfa_state;

    while(head < tail) {
        int cur_dfa_state = queue[head++]; // Dequeue
        int* cur_nfa_subset = get_nfa_subset(cur_dfa_state);
        
        int target_sets[ALPABET_SIZE][MAX_STATES];
        int symbol_seen[ALPABET_SIZE] = {0};
        memset(target_sets, 0, sizeof(target_sets));

        // Collect all possible transitions from this set of NFA states
        for(int i = 0; i < nfa->n_states; ++i) {
            if(!cur_nfa_subset[i]) continue;
            list_foreach(node, nfa->transitions[i]) {
                if(node->symbol == EPSILON) continue;

                unsigned char c = (unsigned char)node->symbol;
                target_sets[c][node->next_state] = 1;
                symbol_seen[c] = 1;
            }
        }
         
        // For each symbol, compute the epsilon closure of the target states and add transitions
        for(int c = 0; c < ALPABET_SIZE; ++c) {
            if(!symbol_seen[c]) continue;

            // Compute epsilon closure of target sets
            memset(e_closure, 0, sizeof(e_closure));
            epsilon_closure_set(nfa, target_sets[c], e_closure);

            int target_dfa_state = get_dfa_state(e_closure, nfa->n_states);

            // If this is a new DFA state, add it to the queue
            if(!enqueued[target_dfa_state]) {
                queue[tail++] = target_dfa_state;
                enqueued[target_dfa_state] = 1;
            }

            // Record transition
            temp_table[transition_count++] = (Transition){
                .from = cur_dfa_state,
                .to = target_dfa_state,
                .symbol = (char)c
            };
        }
    }

    // Create the DFA and add transitions
    DFA dfa = dfa_create(next_dfa_state);
    for(int i = 0; i < transition_count; ++i) {
        Transition t = temp_table[i];
        dfa_add_transition(&dfa, t.from, t.to, t.symbol);
    }

    // Mark accepting states
    for(int i = 0; i < next_dfa_state; ++i) {
        int* nfa_subset = get_nfa_subset(i);
        if(nfa_subset[nfa->accepting]) {
            dfa.accepting[i] = 1;
        }
    }

    return dfa;
}

DFA dfa_minimize(DFA* dfa) {
    int distinguishable[MAX_STATES][MAX_STATES] = {0};

    // Mark accepting vs non-accepting pairs as distinguishable
    for(int i = 0; i < dfa->n_states; ++i) {
        for(int j = i + 1; j < dfa->n_states; ++j) {
            if(dfa->accepting[i] != dfa->accepting[j]) {
                distinguishable[i][j] = 1;
            }
        }
    }

    int changed = 1; // Initialized as 1 to make sure we enter the loop at least once
    while(changed) {
        changed = 0;
        for(int i = 0; i < dfa->n_states; ++i) {
            for (int j = i + 1; j < dfa->n_states; ++j) {
                if(distinguishable[i][j]) continue;

                for(int c = 0; c < ALPABET_SIZE; ++c) {
                    int next_i = dfa_get_transition(dfa, i, (char)c);
                    int next_j = dfa_get_transition(dfa, j, (char)c);

                    if(next_i == NO_TRANSITION && next_j == NO_TRANSITION) continue;
                    
                    int x = next_i < next_j ? next_i : next_j;
                    int y = next_i < next_j ? next_j : next_i;
                    if(next_i == NO_TRANSITION || next_j == NO_TRANSITION || distinguishable[x][y]) {
                        distinguishable[i][j] = 1;
                        changed = 1;
                        break;
                    }
                }
            }
        }
    }

    // Union-Find to group indistinguishable states
    int parent[MAX_STATES];
    int rank[MAX_STATES] = {0};

    for(int i = 0; i < dfa->n_states; ++i) {
        parent[i] = i;
    }

    for(int i = 0; i < dfa->n_states; ++i) {
        for(int j = i + 1; j < dfa->n_states; ++j) {
            if(!distinguishable[i][j]) {
                // Union the sets of i and j
                int root_i = i;
                while(parent[root_i] != root_i) root_i = parent[root_i];
                int root_j = j;
                while(parent[root_j] != root_j) root_j = parent[root_j];

                if(root_i != root_j) {
                    if(rank[root_i] < rank[root_j]) {
                        parent[root_i] = root_j;
                    } else if(rank[root_i] > rank[root_j]) {
                        parent[root_j] = root_i;
                    } else {
                        parent[root_j] = root_i;
                        rank[root_i]++;
                    }
                }
            }
        }
    }

    // Map old states to new states
    int state_map[MAX_STATES];
    int root_to_new_state[MAX_STATES];
    memset(root_to_new_state, -1, sizeof(root_to_new_state));

    int new_state_count = 0;
    for(int i = 0; i < dfa->n_states; ++i) {
        int root = i;
        while(parent[root] != root) root = parent[root];

        if(root_to_new_state[root] == -1) {
            root_to_new_state[root] = new_state_count++;
        }
        state_map[i] = root_to_new_state[root];
    }

    // Create new minimized DFA
    DFA minimized = dfa_create(new_state_count);
    minimized.initial = state_map[dfa->initial];
    for(int i = 0; i < dfa->n_states; ++i) {
        if(dfa->accepting[i]) {
            minimized.accepting[state_map[i]] = 1;
        }
        for(int c = 0; c < ALPABET_SIZE; ++c) {
            int next_state = dfa_get_transition(dfa, i, (char)c);
            if(next_state != NO_TRANSITION) {
                dfa_add_transition(&minimized, state_map[i], state_map[next_state], (char)c);
            }
        }
    }

    return minimized;
}

int dfa_match(DFA* dfa, const char* input) {
    int cur = dfa->initial;
    for(int i = 0; input[i] != '\0'; ++i) {
        char c = input[i];
        cur = dfa_get_transition(dfa, cur, c);
        if(cur == NO_TRANSITION) {
            return 0; // No valid transition, reject
        }
    }
    return dfa->accepting[cur];
}


