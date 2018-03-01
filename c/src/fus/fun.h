#ifndef _FUS_FUN_H_
#define _FUS_FUN_H_

#include "fus.h"


struct fus_arr_t *fus_fun_create(
    struct fus_t *fus, struct fus_name_t *tag,
    struct fus_arr_t *stack, struct fus_arr_t *vars, struct fus_arr_t *code, int code_i, struct fus_arr_t *callstack
);


#endif