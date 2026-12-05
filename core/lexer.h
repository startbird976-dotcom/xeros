#ifndef XEROS_LEXER_H
#define XEROS_LEXER_H
#ifdef __cplusplus
extern "C" {
#endif
typedef enum {
    X_T_EOF=0, X_T_IDENT, X_T_STRING, X_T_NUMBER,
    X_T_COLON, X_T_SEMI, X_T_PLUS, X_T_MINUS, X_T_STAR, X_T_SLASH,
    X_T_LPAREN, X_T_RPAREN, X_T_EQUAL, X_T_UNKNOWN
} XTokenKind;
typedef struct {
    XTokenKind kind;
    char text[512];
    int line;
    int column;
} XToken;
int xrs_lex(const char *source, XToken *out, int capacity, int *error_line, int *error_column);
#ifdef __cplusplus
}
#endif
#endif
