#ifndef _FUS_LEXER_H_
#define _FUS_LEXER_H_

#include "includes.h"

/*
    Lexer usage example:

        const char *text = "1 2 (3 4) 5";
        struct fus_lexer_t lexer;

        int err = fus_lexer_init(&lexer, text);
        if(err)return err;

        while(1){
            int err = fus_lexer_get_word(&lexer);
            if(err)return err;

            if(lexer.token == NULL)break;
            printf("Lexed: %.*s\n", lexer.token_len, lexer.token);
        }

*/

struct fus_lexer_t {
    bool debug;

    int text_len;
    const char *text;

    int token_len;
    const char *token;

    int pos;
    int row;
    int col;
    int indent;
    int indents_size;
    int n_indents;
    int *indents;

    /* If positive, represents a series of "(" tokens being returned.
    If negative, represents a series of ")" tokens being returned. */
    int returning_indents;
};

const int INITIAL_INDENTS_SIZE = 32;

int fus_lexer_get_indent(struct fus_lexer_t *lexer);

int fus_lexer_init(struct fus_lexer_t *lexer, const char *text){
    lexer->debug = false;

    int indents_size = INITIAL_INDENTS_SIZE;
    int *indents = calloc(indents_size, sizeof(indents));
    if(indents == NULL)return 1;

    lexer->text = text;
    lexer->text_len = strlen(text);
    lexer->token = NULL;
    lexer->token_len = 0;
    lexer->pos = 0;
    lexer->row = 0;
    lexer->col = 0;
    lexer->indent = 0;
    lexer->indents_size = indents_size;
    lexer->n_indents = 0;
    lexer->indents = indents;
    lexer->returning_indents = 0;

    RET_IF_NZ(fus_lexer_get_indent(lexer));
    return 0;
}

void fus_lexer_show(FILE *f, struct fus_lexer_t *lexer){
    printf("lexer: %p\n", lexer);
    if(lexer == NULL)return;
    printf("  text = ...\n");
    printf("  pos = %i\n", lexer->pos);
    printf("  row = %i\n", lexer->row);
    printf("  col = %i\n", lexer->col);
    printf("  indent = %i\n", lexer->indent);
    printf("  indents_size = %i\n", lexer->indents_size);
    printf("  n_indents = %i\n", lexer->n_indents);
    printf("  indents:\n");
    for(int i = 0; i < lexer->n_indents; i++){
        printf("    %i\n", lexer->indents[i]);
    }
    printf("  returning_indents = %i\n", lexer->returning_indents);
}

void fus_lexer_start_token(struct fus_lexer_t *lexer){
    lexer->token = lexer->text + lexer->pos;
    lexer->token_len = 0;
}

void fus_lexer_end_token(struct fus_lexer_t *lexer){
    int token_startpos = lexer->token - lexer->text;
    lexer->token_len = lexer->pos - token_startpos;
}

void fus_lexer_set_token(struct fus_lexer_t *lexer, const char *token){
    lexer->token = token;
    lexer->token_len = strlen(token);
}

int fus_lexer_push_indent(struct fus_lexer_t *lexer, int indent){
    if(lexer->n_indents >= lexer->indents_size){
        int indents_size = lexer->indents_size;
        int new_indents_size = indents_size * 2;
        int *new_indents = realloc(lexer->indents, new_indents_size * sizeof(new_indents));
        if(new_indents == NULL)return 1;
        memset(new_indents + indents_size, 0, indents_size);
        lexer->indents = new_indents;
        lexer->indents_size = new_indents_size;
    }

    lexer->n_indents++;
    lexer->indents[lexer->n_indents-1] = indent;
    return 0;
}

void fus_lexer_err_info(struct fus_lexer_t *lexer){
    fprintf(stderr, "@(row=%i, col=%i, pos=%i): ", lexer->row, lexer->col, lexer->pos);
}

int fus_lexer_pop_indent(struct fus_lexer_t *lexer){
    if(lexer->n_indents == 0){
        ERR_INFO(); fus_lexer_err_info(lexer); fprintf(stderr, "Tried to pop an indent, but indents stack is empty\n");
        return 2;
    }
    lexer->n_indents--;
    return 0;
}


char fus_lexer_peek(struct fus_lexer_t *lexer){
    return lexer->text[lexer->pos + 1];
}

char fus_lexer_eat(struct fus_lexer_t *lexer){
    char c = lexer->text[lexer->pos];
    lexer->pos++;
    return c;
}

int fus_lexer_get_indent(struct fus_lexer_t *lexer){
    int indent = 0;
    while(lexer->pos < lexer->text_len){
        char c = lexer->text[lexer->pos];
        if(c == ' '){
            indent++;
            lexer->pos++;
        }else if(c == '\n'){
            /* blank lines don't count towards indentation -- just reset
            the indentation and restart on next line */
            indent = 0;
            lexer->pos++;
        }else if(c != '\0' && isspace(c)){
            ERR_INFO(); fus_lexer_err_info(lexer); fprintf(stderr, "Indented with whitespace other than ' ' (#32): #%i\n", (int)c);
            return 2;
        }else{
            break;
        }
    }
    lexer->indent = indent;
    return 0;
}

void fus_lexer_eat_whitespace(struct fus_lexer_t *lexer){
    while(lexer->pos < lexer->text_len){
        char c = lexer->text[lexer->pos];
        if(c == '\0' || isgraph(c))break;
        lexer->pos++;
    }
}

void fus_lexer_eat_comment(struct fus_lexer_t *lexer){
    /* eat leading '#' */
    lexer->pos++;

    while(lexer->pos < lexer->text_len){
        char c = lexer->text[lexer->pos];
        if(c == '\n')break;
        lexer->pos++;
    }
}

void fus_lexer_get_sym(struct fus_lexer_t *lexer){
    fus_lexer_start_token(lexer);
    while(lexer->pos < lexer->text_len){
        char c = lexer->text[lexer->pos];
        if(c != '_' && !isalnum(c))break;
        lexer->pos++;
    }
    fus_lexer_end_token(lexer);
}

void fus_lexer_get_int(struct fus_lexer_t *lexer){
    fus_lexer_start_token(lexer);

    /* eat leading '-' if present */
    if(lexer->text[lexer->pos] == '-')lexer->pos++;

    while(lexer->pos < lexer->text_len){
        char c = lexer->text[lexer->pos];
        if(!isdigit(c))break;
        lexer->pos++;
    }
    fus_lexer_end_token(lexer);
}

void fus_lexer_get_op(struct fus_lexer_t *lexer){
    fus_lexer_start_token(lexer);
    while(lexer->pos < lexer->text_len){
        char c = lexer->text[lexer->pos];
        if(c == '(' || c == ')' || c == ':' || !isgraph(c) || isalnum(c))break;
        lexer->pos++;
    }
    fus_lexer_end_token(lexer);
}

int fus_lexer_get_str(struct fus_lexer_t *lexer){
    fus_lexer_start_token(lexer);

    /* Include leading '"' */
    lexer->pos++;

    while(lexer->pos < lexer->text_len){
        char c = lexer->text[lexer->pos];
        if(c == '\0'){
            goto err_eof;
        }else if(c == '\n'){
            goto err_eol;
        }else if(c == '"'){
            lexer->pos++;
            break;
        }else if(c == '\\'){
            lexer->pos++;
            char c = lexer->text[lexer->pos];
            if(c == '\0'){
                goto err_eof;
            }else if(c == '\n'){
                goto err_eol;
            }
        }
        lexer->pos++;
    }
    fus_lexer_end_token(lexer);
    return 0;
err_eol:
    ERR_INFO(); fus_lexer_err_info(lexer); fprintf(stderr, "Reached newline while parsing str\n");
    return 2;
err_eof:
    ERR_INFO(); fus_lexer_err_info(lexer); fprintf(stderr, "Reached end of text while parsing str\n");
    return 2;
}

int fus_lexer_get_word(struct fus_lexer_t *lexer){
    while(1){
        /* return "(" or ")" token based on indents? */
        if(lexer->returning_indents != 0)break;

        char c = lexer->text[lexer->pos];
        if(c == '\0'){
            /* Reached end of file; report with NULL token */
            lexer->token = NULL;
            lexer->token_len = 0;
            break;
        }else if(c == '\n'){
            fus_lexer_eat(lexer);
            RET_IF_NZ(fus_lexer_get_indent(lexer));
            int new_indent = lexer->indent;
            while(lexer->n_indents > 0){
                int indent = lexer->indents[lexer->n_indents-1];
                if(new_indent <= indent){
                    RET_IF_NZ(fus_lexer_pop_indent(lexer));
                    lexer->returning_indents--;
                }else{
                    break;
                }
            }
        }else if(isspace(c)){
            fus_lexer_eat_whitespace(lexer);
        }else if(c == ':'){
            fus_lexer_eat(lexer);
            lexer->returning_indents++;
            fus_lexer_push_indent(lexer, lexer->indent);
            break;
        }else if(c == '(' || c == ')'){
            fus_lexer_start_token(lexer);
            fus_lexer_eat(lexer);
            fus_lexer_end_token(lexer);
            break;
        }else if(c == '_' || isalpha(c)){
            fus_lexer_get_sym(lexer);
            break;
        }else if(isdigit(c) || (c == '-' && isdigit(fus_lexer_peek(lexer)))){
            fus_lexer_get_int(lexer);
            break;
        }else if(c == '#'){
            fus_lexer_eat_comment(lexer);
        }else if(c == '"'){
            RET_IF_NZ(fus_lexer_get_str(lexer));
            break;
        }else{
            fus_lexer_get_op(lexer);
            break;
        }
    }
    if(lexer->returning_indents > 0){
        fus_lexer_set_token(lexer, "(");
        lexer->returning_indents--;
        return 0;
    }
    if(lexer->returning_indents < 0){
        fus_lexer_set_token(lexer, ")");
        lexer->returning_indents++;
        return 0;
    }
    return 0;
}


#endif