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

struct fus_arr_t *fus_arr_create(size_t n_values){
    size_t values_size = INT_MIN(n_values, 4);
    struct fus_arr_t *a = calloc(1, sizeof(*a));
    if(a == NULL)return NULL;
    struct fus_value_t *values = calloc(values_size, sizeof(*values));
    if(values == NULL)return NULL;
    a->refcount = 0;
    a->values_size = values_size;
    a->values_offset = 0;
    a->n_values = n_values;
    a->values = values;
    return a;
}

void fus_arr_show(struct fus_arr_t *a){
    printf("arr %p\n", a);
    if(a == NULL)return;
    printf("  refcount = %i\n", a->refcount);
    printf("  values_size = %i\n", (int)a->values_size);
    printf("  values_offset = %i\n", (int)a->values_offset);
    printf("  n_values = %i\n", (int)a->n_values);
    printf("  values:\n");
    for(int i = 0; i < a->n_values; i++){
        printf("    type %i\n", a->values[i].type);
    }
}

int fus_arr_expand(struct fus_arr_t *a){
    size_t values_size = a->values_size;
    size_t new_values_size = values_size * 2;
    struct fus_value_t *new_values = realloc(a->values, sizeof(*new_values) * new_values_size);
    if(new_values == NULL)return 1;

    memset(new_values + values_size, 0, values_size * sizeof(*new_values));

    a->values_size = new_values_size;
    a->values = new_values;
    return 0;
}


#endif