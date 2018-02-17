
#include "fus/fus.h"


int main(){
    struct fus_t *fus = fus_create();
    if(fus == NULL)return 1;

    fus_show(fus);

    printf("IT WORKED\n");
    return 0;
}
