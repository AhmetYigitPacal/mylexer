#ifndef REGEX_H
#define REGEX_H

#include "nfa.h"

#define CONCAT '.'
#define UNION '+'
#define KLEENE '*'

typedef enum {
    ESC_DOT = 256,
    ESC_PLUS,
    ESC_STAR,
    ESC_LPAREN,
    ESC_RPAREN,
    ESC_BACKSLASH,
    ESC_EPSILON
} EscapedChar;

int is_operator(char c);
int precedence(char c);

int map_escaped_char(char c);
char map_to_char(int code);

void preprocess(const char* regex, int* output);
void to_postfix(const int* regex, int* output);

NFA single_char_nfa(char c);

    NFA postfix_to_nfa(const int* postfix);

#endif // REGEX_H