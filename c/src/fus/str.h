#ifndef _FUS_STR_H_
#define _FUS_STR_H_

#include "fus.h"


struct fus_str_t {
    int refcount;
    int size;
    char *data;
};

struct fus_str_t *fus_str_create(int size);
void fus_str_attach(struct fus_str_t *s);
void fus_str_detach(struct fus_str_t *s, bool free_when_refcount_zero);


#endif