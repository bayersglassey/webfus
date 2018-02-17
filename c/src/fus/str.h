#ifndef _FUS_STR_H_
#define _FUS_STR_H_

#include "fus.h"


struct fus_str_t {
    int refcount;
    size_t size;
    char *data;
};

struct fus_str_t *fus_str_create(size_t size){
    struct fus_str_t *s = calloc(1, sizeof(*s));
    if(s == NULL)return NULL;
    char *data = calloc(size, 1);
    if(data == NULL)return NULL;
    s->refcount = 0;
    s->size = size;
    s->data = data;
    return s;
}


#endif