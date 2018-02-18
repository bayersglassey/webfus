
#include "fus/fus.h"
#include "fus/lexer.h"


int main(){
    struct fus_t *fus = fus_create();
    if(fus == NULL)return 1;

    const char *text = "mkobj 12 ='x \"Hallo!\" ='y";
    struct fus_lexer_t lexer;
    RET_IF_NZ(fus_lexer_init(&lexer, text));
    while(1){
        RET_IF_NZ(fus_lexer_get_word(&lexer));
        if(lexer.token == NULL)break;
        printf("Got: %.*s\n", lexer.token_len, lexer.token);
    }

    struct fus_arr_t *a = fus_arr_create(3);
    fus_arr_set(a, 0, fus_value_name(fus->name_null));
    fus_arr_set(a, 1, fus_value_name(fus->name_true));
    fus_arr_set(a, 2, fus_value_name(fus->name_false));
    fus_arr_push(a, fus_value_int(10));
    fus_arr_push(a, fus_value_int(20));
    fus_arr_push(a, fus_value_str(fus_str_create_dup("A string\nWith funky \"\b\" character")));
    fus_arr_show(a);

    printf("IT WORKED\n");
    return 0;
}
