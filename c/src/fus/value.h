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
    } data;
};

#endif