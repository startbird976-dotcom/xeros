#include "lexer.h"
#include <ctype.h>
#include <stddef.h>
#include <string.h>

static int add_token(XToken *out, int cap, int *n, XTokenKind kind,
                     const char *src, size_t len, int line, int col) {
    if (*n >= cap || len >= sizeof(out[0].text)) return 0;
    out[*n].kind = kind;
    memcpy(out[*n].text, src, len);
    out[*n].text[len] = '\0';
    out[*n].line = line;
    out[*n].column = col;
    ++*n;
    return 1;
}

int xrs_lex(const char *s, XToken *out, int cap, int *error_line, int *error_column) {
    if (!s || !out || cap < 1) return -1;
    int n = 0, line = 1, col = 1;
#define LEX_ERROR(code) do { if (error_line) *error_line = line; if (error_column) *error_column = col; return (code); } while (0)
    if (error_line) *error_line = 1;
    if (error_column) *error_column = 1;
    size_t i = 0;
    while (s[i]) {
        unsigned char c = (unsigned char)s[i];
        if (c == ' ' || c == '\t' || c == '\r') { ++i; ++col; continue; }
        if (c == '\n') { ++i; ++line; col = 1; continue; }
        if (c == '/' && s[i+1] == '/') {
            while (s[i] && s[i] != '\n') { ++i; ++col; }
            continue;
        }
        int start_col = col;
        if (isalpha(c) || c == '_' || c == '$' || c == '@' || c == '#' || c == '&') {
            size_t start = i++;
            ++col;
            while (isalnum((unsigned char)s[i]) || s[i] == '_') { ++i; ++col; }
            if (!add_token(out, cap, &n, X_T_IDENT, s+start, i-start, line, start_col)) LEX_ERROR(-2);
            continue;
        }
        if (isdigit(c)) {
            size_t start = i++;
            ++col;
            while (isdigit((unsigned char)s[i]) || s[i] == '.') { ++i; ++col; }
            if (!add_token(out, cap, &n, X_T_NUMBER, s+start, i-start, line, start_col)) LEX_ERROR(-2);
            continue;
        }
        if (c == '"') {
            size_t start = ++i;
            ++col;
            while (s[i] && s[i] != '"') {
                if (s[i] == '\n') LEX_ERROR(-3);
                if (s[i] == '\\' && s[i+1]) { i += 2; col += 2; }
                else { ++i; ++col; }
            }
            if (!s[i]) LEX_ERROR(-3);
            if (!add_token(out, cap, &n, X_T_STRING, s+start, i-start, line, start_col)) LEX_ERROR(-2);
            ++i; ++col;
            continue;
        }
        XTokenKind kind = X_T_UNKNOWN;
        switch (c) {
            case ':': kind=X_T_COLON; break; case ';': kind=X_T_SEMI; break;
            case '+': kind=X_T_PLUS; break; case '-': kind=X_T_MINUS; break;
            case '*': kind=X_T_STAR; break; case '/': kind=X_T_SLASH; break;
            case '(': kind=X_T_LPAREN; break; case ')': kind=X_T_RPAREN; break;
            case '=': kind=X_T_EQUAL; break;
            default: LEX_ERROR(-4);
        }
        if (!add_token(out, cap, &n, kind, s+i, 1, line, start_col)) LEX_ERROR(-2);
        ++i; ++col;
    }
    if (n >= cap) LEX_ERROR(-2);
    out[n].kind = X_T_EOF;
    out[n].text[0] = '\0';
    out[n].line = line;
    out[n].column = col;
    return n+1;
#undef LEX_ERROR
}
