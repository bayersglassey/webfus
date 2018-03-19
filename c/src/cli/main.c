
#include "fus/fus.h"
#include "fus/lexer.h"
#include "fus/parser.h"

void print_help(){
    printf(
        "WEBFUS\n"
        "\n"
        "Options:\n"
        "  -h / --help   Print this help message\n"
        "  -f            Load FUS code from file\n"
        "  -c            Load FUS code from next command-line argument\n"
        "  -T            Run tests in ../fus/tests.fus\n"
        "  -Ta           Run test of struct fus_arr_t\n"
        "  -Tl           Run test of struct fus_lexer_t\n"
        "  -Tp           Run test of struct fus_parser_t\n"
        "  -r            Run test of fus_state_run()\n"
        "  -M            Load as modules\n"
        "  -d            Turn on debugging\n"
    );
}

int test_lexer(char *text, bool debug){
    printf("Lexing text: %s\n", text);

    struct fus_lexer_t lexer;
    lexer.debug = debug;
    RET_IF_NZ(fus_lexer_init(&lexer, text));
    while(1){
        RET_IF_NZ(fus_lexer_get_word(&lexer));
        if(lexer.token == NULL)break;
        printf("Got token: %.*s\n", lexer.token_len, lexer.token);
    }

    return 0;
}

int test_parser(char *text, bool debug){
    printf("Parsing text: %s\n", text);

    struct fus_t *fus = fus_create();
    if(fus == NULL)return 1;

    struct fus_parser_t parser;
    RET_IF_NZ(fus_parser_init(&parser, fus));
    parser.debug = true;
    RET_IF_NZ(fus_parser_parse(&parser, text));
    struct fus_arr_t *a = fus_parser_get(&parser);
    printf("Parsed: "); fus_arr_show_recurse(stdout, a, 0); printf("\n");

    return 0;
}

int test_run(char *text, bool debug){
    printf("Parsing + running text: %s\n", text);

    struct fus_t *fus = fus_create();
    if(fus == NULL)return 1;

    struct fus_parser_t parser;
    RET_IF_NZ(fus_parser_init(&parser, fus));
    parser.debug = debug;
    RET_IF_NZ(fus_parser_parse(&parser, text));
    struct fus_arr_t *code = fus_parser_get(&parser);

    struct fus_state_t *state = fus_state_create(fus);
    if(state == NULL)return 1;
    state->debug = debug;
    RET_IF_NZ(fus_state_load_code(state, code));
    RET_IF_NZ(fus_state_run(state));

    return 0;
}

int test_modules(char *text, bool debug){
    printf("Parsing text + loading as modules: %s\n", text);

    struct fus_t *fus = fus_create();
    if(fus == NULL)return 1;

    struct fus_parser_t parser;
    RET_IF_NZ(fus_parser_init(&parser, fus));
    parser.debug = debug;
    RET_IF_NZ(fus_parser_parse(&parser, text));
    struct fus_arr_t *code = fus_parser_get(&parser);

    RET_IF_NZ(fus_load_modules(fus, code, "[filename]"));

    return 0;
}

int test_arr(bool debug){
    struct fus_t *fus = fus_create();
    if(fus == NULL)return 1;


    struct fus_arr_t *a = fus_arr_create(fus->name_arr, 6);
    if(a == NULL)return 1;

    fus_arr_set(a, 0, fus_value_name(fus->name_null));
    fus_arr_set(a, 1, fus_value_name(fus->name_true));
    fus_arr_set(a, 2, fus_value_name(fus->name_false));
    fus_arr_set(a, 3, fus_value_int(10));
    fus_arr_set(a, 4, fus_value_int(20));
    fus_arr_set(a, 5, fus_value_str(fus_str_create_dup("A string\nWith funky \"\b\" character")));
    fus_arr_show(stdout, a);

    RET_IF_NZ(fus_arr_extend(a, a));
    fus_arr_show(stdout, a);


    struct fus_arr_t *a2 = fus_arr_create(fus->name_arr, 0);
    if(a2 == NULL)return 1;

    fus_arr_show(stdout, a2);
    RET_IF_NZ(fus_arr_push(a2, fus_value_str(fus_str_create_dup("A"))));
    RET_IF_NZ(fus_arr_push(a2, fus_value_str(fus_str_create_dup("B"))));
    RET_IF_NZ(fus_arr_push(a2, fus_value_str(fus_str_create_dup("C"))));
    fus_arr_show(stdout, a2);
    RET_IF_NZ(fus_arr_extend(a2, a));
    fus_arr_show(stdout, a2);


    return 0;
}

int main(int n_args, char *args[]){
    char *text =
        "mkobj(x y) 12 ='x \"Hallo!\" ='y\n"
        "mkfun():\n"
        "   do: dup .x over .y +\n"
        "   return\n"
        "=.sum"
    ;
    bool should_free_text = false;

    if(n_args == 1){
        print_help();
        return 0;
    }

    bool debug = false;

    for(int i = 1; i < n_args; i++){
        if(strcmp(args[i], "-h") == 0 || strcmp(args[i], "--help") == 0){
            print_help();
        }else if(strcmp(args[i], "-f") == 0){
            i++;
            char *filename = args[i];
            char *buffer = load_file(filename);
            if(buffer == NULL)return 1;

            text = buffer;
            should_free_text = true;
        }else if(strcmp(args[i], "-c") == 0){
            i++;
            char *code = args[i];

            text = code;
            should_free_text = false;
        }else if(strcmp(args[i], "-Tl") == 0){
            RET_IF_NZ(test_lexer(text, debug));
        }else if(strcmp(args[i], "-Tp") == 0){
            RET_IF_NZ(test_parser(text, debug));
        }else if(strcmp(args[i], "-Ta") == 0){
            RET_IF_NZ(test_arr(debug));
        }else if(strcmp(args[i], "-r") == 0){
            RET_IF_NZ(test_run(text, debug));
        }else if(strcmp(args[i], "-M") == 0){
            RET_IF_NZ(test_modules(text, debug));
        }else if(strcmp(args[i], "-T") == 0){
            char *buffer = load_file("../fus/tests.fus");
            if(buffer == NULL)return 1;
            RET_IF_NZ(test_run(buffer, debug));
            free(buffer);
        }else if(strcmp(args[i], "-d") == 0){
            debug = true;
        }else{
            printf("Unrecognized option: %s\n", args[i]); return 2;
        }
    }

    printf("IT WORKED\n");
    return 0;
}
