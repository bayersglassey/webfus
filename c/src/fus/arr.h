#ifndef _FUS_ARR_H_
#define _FUS_ARR_H_

#include "fus.h"


struct fus_arr_t {
    int refcount;
    int values_size;
    int values_start;
    int values_end;
    struct fus_value_t *values;
};

struct fus_arr_t *fus_arr_create(int n_values);
void fus_arr_show(struct fus_arr_t *a);
void fus_arr_attach(struct fus_arr_t *a);
void fus_arr_detach(struct fus_arr_t *a, bool free_when_refcount_zero);
int fus_arr_expand(struct fus_arr_t *a, bool left);
int fus_arr_push(struct fus_arr_t *a, struct fus_value_t value);
int fus_arr_pop(struct fus_arr_t *a, struct fus_value_t *value_ptr);


#endif