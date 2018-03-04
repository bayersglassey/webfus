
#include "fus.h"

struct fus_arr_t *fus_fun_create(
    struct fus_t *fus, struct fus_name_t *tag,
    struct fus_arr_t *stack, struct fus_arr_t *vars, struct fus_arr_t *code, int code_i, struct fus_arr_t *callstack
){
    struct fus_arr_t *a = fus_arr_create(tag, FUS_FUN_FIELDS);
    if(a == NULL)return NULL;

    if(stack == NULL){
        stack = fus_arr_create(fus->name_arr, 0);
        if(stack == NULL)return NULL;
    }
    if(vars == NULL){
        vars = fus_arr_create(fus->name_obj, 0);
        if(vars == NULL)return NULL;
    }
    if(code == NULL){
        code = fus_arr_create(fus->name_arr, 0);
        if(code == NULL)return NULL;
    }
    if(callstack == NULL){
        callstack = fus_arr_create(fus->name_arr, 0);
        if(callstack == NULL)return NULL;
    }

    fus_arr_set(a, FUS_FUN_FIELD_STACK, fus_value_arr(stack));
    fus_arr_set(a, FUS_FUN_FIELD_VARS, fus_value_arr(vars));
    fus_arr_set(a, FUS_FUN_FIELD_CODE, fus_value_arr(code));
    fus_arr_set(a, FUS_FUN_FIELD_CODE_I, fus_value_int(code_i));
    fus_arr_set(a, FUS_FUN_FIELD_CALLSTACK, fus_value_arr(callstack));
    return a;
}

struct fus_arr_t *fus_fun_get_stack(struct fus_arr_t *a){
    return fus_arr_get(a, FUS_FUN_FIELD_STACK).u.a;
}

void fus_fun_set_stack(struct fus_arr_t *a, struct fus_arr_t *stack){
    fus_arr_set(a, FUS_FUN_FIELD_STACK, fus_value_arr(stack));
}

int fus_fun_get_next(struct fus_arr_t *a, struct fus_t *fus, struct fus_value_t *value_ptr){
    a->tag = fus->name_proc;
    struct fus_arr_t *stack = fus_fun_get_stack(a);
    struct fus_arr_t *new_stack = fus_arr_unique(stack);

    struct fus_value_t value;
    RET_IF_NZ(fus_arr_pop(new_stack, &value));
    fus_fun_set_stack(a, new_stack);
    if(value_ptr != NULL)*value_ptr = value;
    return 0;
}

