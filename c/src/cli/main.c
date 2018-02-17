
#include "fus/fus.h"
#include "fus/lexer.h"


int main(){
    struct fus_t *fus = fus_create();
    if(fus == NULL)return 1;

    fus_show(fus);

    const char *text = "mkobj 12 ='x \"Hallo!\" ='y";
    struct fus_lexer_t lexer;
    RET_IF_NZ(fus_lexer_init(&lexer, text));
    while(1){
        RET_IF_NZ(fus_lexer_get_word(&lexer));
        if(lexer.token == NULL)break;
        printf("Got: %.*s\n", (int)lexer.token_len, lexer.token);
    }

    printf("IT WORKED\n");
    return 0;
}
