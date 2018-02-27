
#include "fus.h"

struct fus_name_t *fus_name_create(const char *data, int data_len, fus_name_action *action){
    struct fus_name_t *name = malloc(sizeof(*name));
    if(name == NULL)return NULL;
    name->data = strndup(data, data_len);
    name->action = action;
    return name;
}

void fus_name_show_simple(FILE *f, struct fus_name_t *name){
    if(name == NULL)fprintf(f, "<NULL NAME>");
    else if(name->data == NULL)fprintf(f, "<NULL NAME DATA>");
    else fprintf(f, name->data);
}
