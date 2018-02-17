#ifndef _FUS_ARR_H_
#define _FUS_ARR_H_

#include "fus.h"


struct fus_arr_t {
    int refcount;
    size_t values_size;
    size_t values_offset;
    size_t n_values;
    struct fus_value_t *values;
};

struct fus_arr_t *fus_arr_create(size_t values_size){
    struct fus_arr_t *a = calloc(1, sizeof(*a));
    if(a == NULL)return NULL;
    struct fus_value_t *values = calloc(values_size, sizeof(*values));
    if(values == NULL)return NULL;
    a->refcount = 0;
    a->values_size = values_size;
    a->values_offset = 0;
    a->n_values = 0;
    a->values = values;
    return a;
}


#endif