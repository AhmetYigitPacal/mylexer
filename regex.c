#include "regex.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>

int is_operator(char c) {
    return c == CONCAT || c == UNION || c == KLEENE;
}

int precedence(char c) {
    if (c == KLEENE) return 3;
    if (c == CONCAT) return 2;
    if (c == UNION) return 1;
    return 0;
}

int map_escaped_char(char c) {
    switch(c) {
        case '.': return ESC_DOT;
        case '+': return ESC_PLUS;
        case '*': return ESC_STAR;
        case '(': return ESC_LPAREN;
        case ')': return ESC_RPAREN;
        case '\\': return ESC_BACKSLASH;
        case 'e': return ESC_EPSILON;
        default: return -1;
    }
}

char map_to_char(int code) {
    switch(code) {
        case ESC_DOT: return '.';
        case ESC_PLUS: return '+';
        case ESC_STAR: return '*';
        case ESC_LPAREN: return '(';
        case ESC_RPAREN: return ')';
        case ESC_BACKSLASH: return '\\';
        case ESC_EPSILON: return EPSILON;
        default: return (char)code;
    }
}

void preprocess(const char* regex, int* output) {
    int i = 0, j = 0;
    while(regex[i]) {
        if(regex[i] == '\\' && regex[i + 1]) {
            output[j++] = map_escaped_char(regex[i + 1]);
            i += 2; // Skip the backslash and the escaped character
            
        } else {
            output[j++] = regex[i++];
        }

        char cur = output[j - 1];
        char next = regex[i];

        int cur_is_operand = ((!is_operator(cur) && cur != '(' && cur != '\\' && cur != '\0') 
            || cur == ')' || cur == KLEENE) || (j > 1 && output[j-2] == '\\');

        int next_is_operand = ((!is_operator(next) && next != ')' && next != '\0') || next == '(' || next == '\\');

        if(cur_is_operand && next_is_operand) {
            output[j++] = CONCAT; // Insert explicit concatenation operator
        }
    }

    output[j] = '\0';
}

void to_postfix(const int* regex, int* output) {
    int stack[256];
    int top = -1, i = 0, j = 0;

    while(regex[i]) {
        char c = regex[i];
        if(is_operator(c)) {
            while(top >= 0 && precedence(stack[top]) >= precedence(c)) {
                output[j++] = stack[top--];
            }
            stack[++top] = c;
            ++i;

        } else if(c == '(') {
            stack[++top] = c;
            ++i;

        } else if(c == ')') {
            while(stack[top] != '(') {
                assert(top >= 0 && "Mismatched parentheses");
                output[j++] = stack[top--];
            }
            assert(stack[top] == '(' && "Mismatched parentheses");
            --top;
            ++i;

        } else {
            output[j++] = regex[i++];
        }
    }

    while(top >= 0) {
        assert(stack[top] != '(' && "Mismatched parentheses"); // Ensure there are no unmatched '('s
        output[j++] = stack[top--];
    }

    output[j] = '\0';
}

NFA single_char_nfa(char c) {
    NFA nfa = nfa_create(2);
    nfa.initial = 0;
    nfa.accepting = 1;
    nfa_add_transition(&nfa, 0, 1, c);
    return nfa;
}

NFA postfix_to_nfa(const int* postfix) {
    NFA stack[256];
    int top = -1;

    for(int i = 0; postfix[i]; ++i) {
        int c = postfix[i];
        if(c == CONCAT) {
            NFA s2 = stack[top--];
            NFA s1 = stack[top--];
            stack[++top] = nfa_concat(&s1, &s2);
            nfa_destroy(&s1);
            nfa_destroy(&s2);

        } else if(c == UNION) {
            NFA s2 = stack[top--];
            NFA s1 = stack[top--];
            stack[++top] = nfa_union(&s1, &s2);
            nfa_destroy(&s1);
            nfa_destroy(&s2);

        } else if(c == KLEENE) {
            NFA s = stack[top--];
            stack[++top] = nfa_kleene_star(&s);
            nfa_destroy(&s);

        } else {
            stack[++top] = single_char_nfa(map_to_char(c));
        }
    }

    return stack[top];
}