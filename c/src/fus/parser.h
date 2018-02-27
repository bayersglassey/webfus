#ifndef _FUS_PARSER_H_
#define _FUS_PARSER_H_

#include "fus.h"

/*
    Parser usage example:

        const char *text = "1 2 (3 4) 5";

        struct fus_t *fus = fus_create();

        struct fus_parser_t parser;
        RET_IF_NZ(fus_parser_init(&parser, fus));
        RET_IF_NZ(fus_parser_parse(&parser, text));

        struct fus_arr_t *a = fus_parser_get(&parser);
        printf("Parsed: "); fus_arr_show_simple(stdout, a); printf("\n");

*/


struct fus_parser_t {
    bool debug;
    struct fus_t *fus;
    struct fus_arr_t *current;
    struct fus_arr_t *stack;
};

int fus_parser_init(struct fus_parser_t *parser, struct fus_t *fus){
    parser->fus = fus;
    parser->current = NULL;

    parser->debug = false;

    parser->stack = fus_arr_create(fus->name_arr, 0);
    if(parser->stack == NULL)return 1;

    return 0;
}

bool fus_parser_done(struct fus_parser_t *parser){
    return parser->current != NULL && fus_arr_len(parser->stack) == 0;
}

struct fus_arr_t *fus_parser_get(struct fus_parser_t *parser){
    if(!fus_parser_done(parser)){
        ERR_INFO(); fprintf(stderr, "Parser not done parsing yet!\n");
        return NULL;
    }
    struct fus_arr_t *a = parser->current;
    parser->current = NULL;
    return a;
}

int fus_parser_parse_str(struct fus_parser_t *parser, const char *s_in, size_t s_in_len, char **s_out_ptr){
    char *s_out = malloc(s_in_len + 1);
    if(s_out == NULL)return 1;
    char *s_out0 = s_out;

    for(int i = 0; i < s_in_len; i++){
        char c = s_in[i];
        if(c == '\\'){
            i++;
            c = s_in[i];
        }
        *s_out = c;
        s_out++;
    }

    *s_out = '\0';
    *s_out_ptr = s_out0;
    return 0;
}

int fus_parser_parse(struct fus_parser_t *parser, const char *text){
    if(parser->current == NULL){
        parser->current = fus_arr_create(parser->fus->name_arr, 0);
        if(parser->current == NULL)return 1;
    }

    struct fus_t *fus = parser->fus;
    struct fus_arr_t *current = parser->current;
    struct fus_arr_t *stack = parser->stack;

    struct fus_lexer_t lexer;
    RET_IF_NZ(fus_lexer_init(&lexer, text));

    while(1){
        RET_IF_NZ(fus_lexer_get_word(&lexer));
        if(lexer.token == NULL)break;

        if(parser->debug){
            print_tabs(stdout, fus_arr_len(stack));
            printf("Parsing: %.*s\n", lexer.token_len, lexer.token);
        }

        int token_len;
        #define TOKEN_IS(TOKEN) (token_len = strlen(TOKEN), lexer.token_len == token_len && strncmp(TOKEN, lexer.token, token_len) == 0)

        if(TOKEN_IS("(")){
            RET_IF_NZ(fus_arr_push(stack, fus_value_arr(current)));
            current = fus_arr_create(fus->name_arr, 0);
            if(current == NULL)return 1;
        }else if(TOKEN_IS(")")){
            struct fus_arr_t *previous = current;
            struct fus_value_t value;
            RET_IF_NZ(fus_arr_pop(stack, &value));
            current = value.u.a;
            RET_IF_NZ(fus_arr_push(current, fus_value_arr(previous)));
        }else if(isdigit(lexer.token[0]) || (lexer.token[0] == '-' && lexer.token_len > 1 && isdigit(lexer.token[1]))){
            int i = atoi(lexer.token);
            RET_IF_NZ(fus_arr_push(current, fus_value_int(i)));
        }else if(lexer.token[0] == '"'){
            char *s = NULL;
            RET_IF_NZ(fus_parser_parse_str(parser, lexer.token+1, lexer.token_len-2, &s));
            struct fus_str_t *ss = fus_str_create(s);
            if(ss == NULL)return 1;
            RET_IF_NZ(fus_arr_push(current, fus_value_str(ss)));
        }else{
            struct fus_name_t *name = fus_add_name(fus, lexer.token, lexer.token_len, NULL);
            if(name == NULL)return 1;
            RET_IF_NZ(fus_arr_push(current, fus_value_name(name)));
        }

        #undef TOKEN_IS
    }

    parser->current = current;
    parser->stack = stack;

    return 0;
}


#endif