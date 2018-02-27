#ifndef _FUS_NAME_H_
#define _FUS_NAME_H_

#include "fus.h"


struct fus_name_t {
    const char *data;
    fus_name_action *action;
};

struct fus_name_t *fus_name_create(const char *data, int data_len, fus_name_action *action);
void fus_name_show_simple(FILE *f, struct fus_name_t *name);

#endif