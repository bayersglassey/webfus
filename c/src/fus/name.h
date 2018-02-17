#ifndef _FUS_NAME_H_
#define _FUS_NAME_H_

#include "fus.h"


struct fus_name_t {
    const char *data;
};

struct fus_name_t *fus_name_create(const char *data){
    struct fus_name_t *name = malloc(sizeof(*name));
    if(name == NULL)return NULL;
    name->data = strdup(data);
    return name;
}

#endif