#ifndef _FUS_H_
#define _FUS_H_

struct fus_value_t;
struct fus_name_t;
struct fus_str_t;
struct fus_arr_t;
struct fus_t;
struct fus_state_t;


#include "includes.h"
#include "value.h"
#include "code.h"
#include "arr.h"
#include "obj.h"
#include "fun.h"
#include "actions.h"
#include "name.h"
#include "str.h"
#include "state.h"


struct fus_t {
    int names_size;
    int n_names;
    struct fus_name_t **names;
    #define FUS_OP_NOCLOBBER(NAME, TOKEN)     struct fus_name_t *NAME;
    #define FUS_OP(NAME, TOKEN) FUS_OP_NOCLOBBER(name_##NAME, TOKEN)
    #define FUS_NAME(NAME) FUS_OP(NAME, #NAME)
    #include "names.h"
    #undef FUS_NAME
    #undef FUS_OP
    #undef FUS_OP_NOCLOBBER

    struct fus_arr_t *modules;
};


struct fus_t *fus_create();
void fus_show(FILE *f, struct fus_t *fus);

int fus_expand_names(struct fus_t *fus);
struct fus_name_t *fus_find_name(struct fus_t *fus, const char *data, int data_len);
struct fus_name_t *fus_add_name(struct fus_t *fus, const char *data, int data_len, fus_name_action *action);

int fus_load_modules(struct fus_t *fus, struct fus_arr_t *code, const char *filename);
int fus_load_module(struct fus_t *fus, struct fus_name_t *name, struct fus_arr_t *code);
int fus_def(struct fus_t *fus, struct fus_name_t *name, struct fus_arr_t *code);

#endif