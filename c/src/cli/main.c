
#include "fus/fus.h"


int main(){
    struct fus_t *fus = fus_create();
    if(fus == NULL)return 1;

    fus_show(fus);

    fus_add_name(fus, "null");
    fus_add_name(fus, "true");
    fus_add_name(fus, "false");
    fus_add_name(fus, "int");
    fus_add_name(fus, "bool");
    fus_add_name(fus, "str");
    fus_add_name(fus, "arr");
    fus_add_name(fus, "err");
    fus_add_name(fus, "fun");
    fus_add_name(fus, "iter");

    fus_add_name(fus, "dup");
    fus_add_name(fus, "drop");
    fus_add_name(fus, "swap");
    fus_add_name(fus, "nip");
    fus_add_name(fus, "tuck");
    fus_add_name(fus, "over");

    fus_show(fus);

    printf("IT WORKED\n");
    return 0;
}
