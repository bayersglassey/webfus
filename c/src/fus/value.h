#ifndef _FUS_VALUE_H_
#define _FUS_VALUE_H_

#define FUS_TYPE_INT      0
#define FUS_TYPE_SYM      1
#define FUS_TYPE_STR      2
#define FUS_TYPE_ARR      3
#define FUS_TYPE_NAME     4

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

void fus_value_show_simple(FILE *f, struct fus_value_t value);
void fus_value_show_recurse(FILE *f, struct fus_value_t value, int depth);
void fus_value_attach(struct fus_value_t value);
void fus_value_detach(struct fus_value_t value, bool free_when_refcount_zero);
struct fus_value_t fus_value_int(int i);
struct fus_value_t fus_value_sym(struct fus_name_t *name);
struct fus_value_t fus_value_bool(struct fus_t *fus, bool b);
struct fus_value_t fus_value_arr(struct fus_arr_t *a);
struct fus_value_t fus_value_str(struct fus_str_t *s);
struct fus_value_t fus_value_name(struct fus_name_t *name);
bool fus_value_is_int(struct fus_t *fus, struct fus_value_t value);
bool fus_value_is_sym(struct fus_t *fus, struct fus_value_t value);
bool fus_value_is_bool(struct fus_t *fus, struct fus_value_t value);
bool fus_value_is_true(struct fus_t *fus, struct fus_value_t value);
bool fus_value_is_str(struct fus_t *fus, struct fus_value_t value);
bool fus_value_is_arr(struct fus_t *fus, struct fus_value_t value);
bool fus_value_is_obj(struct fus_t *fus, struct fus_value_t value);
bool fus_value_is_fun(struct fus_t *fus, struct fus_value_t value);
bool fus_value_is_proc(struct fus_t *fus, struct fus_value_t value);
bool fus_value_is_iter(struct fus_t *fus, struct fus_value_t value);
bool fus_value_eq(struct fus_value_t value_x, struct fus_value_t value_y);

#endif