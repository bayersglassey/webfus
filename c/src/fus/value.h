#ifndef _FUS_VALUE_H_
#define _FUS_VALUE_H_

#include "fus.h"


struct fus_value_t {
    int type;
    union {
        int i;
        struct fus_str_t *s;
        struct fus_arr_t *a;
        struct fus_name_t *name;
    } u;
};

void fus_value_attach(struct fus_value_t value);
void fus_value_detach(struct fus_value_t value, bool free_when_refcount_zero);

#endif