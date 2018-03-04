#ifndef _FUS_FUN_H_
#define _FUS_FUN_H_

#define FUS_FUN_FIELD_STACK  0
#define FUS_FUN_FIELD_VARS   1
#define FUS_FUN_FIELD_CODE   2
#define FUS_FUN_FIELD_CODE_I     3
#define FUS_FUN_FIELD_CALLSTACK  4
#define FUS_FUN_FIELDS           5

#include "fus.h"


struct fus_arr_t *fus_fun_create(
    struct fus_t *fus, struct fus_name_t *tag,
    struct fus_arr_t *stack, struct fus_arr_t *vars, struct fus_arr_t *code, int code_i, struct fus_arr_t *callstack
);

struct fus_arr_t *fus_fun_get_stack(struct fus_arr_t *a);
void fus_fun_set_stack(struct fus_arr_t *a, struct fus_arr_t *stack);
int fus_fun_get_next(struct fus_arr_t *a, struct fus_t *fus, struct fus_value_t *value_ptr);


#endif