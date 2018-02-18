
#include "fus.h"

struct fus_name_t *fus_name_create(const char *data){
    struct fus_name_t *name = malloc(sizeof(*name));
    if(name == NULL)return NULL;
    name->data = strdup(data);
    return name;
}
