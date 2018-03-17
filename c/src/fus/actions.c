
#include "fus.h"

#define PUSH_AS_NAME(NAME) \
    int fus_##NAME##_action(struct fus_state_t *state){ \
        return fus_arr_push(state->stack, fus_value_name(state->fus->NAME)); \
    }

#define ASSERT_TYPE(fus, value, typecheck) \
    if(!typecheck(fus, value)){ \
        ERR_INFO(); \
        fprintf(stderr, "Wrong type: "); \
        fus_value_show_simple(stderr, value); \
        fprintf(stderr, "\n"); \
        return 2; \
    }

#define NOT_YET_IMPLEMENTED() \
    ERR_INFO(); fprintf(stderr, "Not yet implemented\n"); return 2;
#define NOT_YET_IMPLEMENTED_MODULES() \
    ERR_INFO(); fprintf(stderr, "This action has no runtime behaviour. " \
        "If you're using modules, try running webfus with the \"-M\" " \
        "command-line option.\n"); return 2;

#define UNARY_ACTION(typecheck, state, value_x) \
    RET_IF_NZ(fus_arr_assert_len(state->stack, 1)); \
    struct fus_value_t value_x = fus_arr_get_last(state->stack); \
    if(!typecheck(state->fus, value_x)){ \
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type)); \
        return 0; \
    }

#define BINARY_ACTION(typecheck, state, value_x, value_y) \
    RET_IF_NZ(fus_arr_assert_len(state->stack, 2)); \
    struct fus_value_t value_y; \
    RET_IF_NZ(fus_arr_pop(state->stack, &value_y)); \
    struct fus_value_t value_x = fus_arr_get_last(state->stack); \
    if(!typecheck(state->fus, value_x) || !typecheck(state->fus, value_y)){ \
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type)); \
        return 0; \
    }

#define UNARY_INT_ACTION(state, value_x) UNARY_ACTION(fus_value_is_int, state, value_x)
#define BINARY_INT_ACTION(state, value_x, value_y) BINARY_ACTION(fus_value_is_int, state, value_x, value_y)
#define UNARY_BOOL_ACTION(state, value_x) UNARY_ACTION(fus_value_is_bool, state, value_x)
#define BINARY_BOOL_ACTION(state, value_x, value_y) BINARY_ACTION(fus_value_is_bool, state, value_x, value_y)
#define UNARY_ARR_ACTION(state, value_x) UNARY_ACTION(fus_value_is_arr, state, value_x)
#define BINARY_ARR_ACTION(state, value_x, value_y) BINARY_ACTION(fus_value_is_arr, state, value_x, value_y)
#define UNARY_STR_ACTION(state, value_x) UNARY_ACTION(fus_value_is_str, state, value_x)
#define BINARY_STR_ACTION(state, value_x, value_y) BINARY_ACTION(fus_value_is_str, state, value_x, value_y)




PUSH_AS_NAME(name_null)
PUSH_AS_NAME(name_true)
PUSH_AS_NAME(name_false)
PUSH_AS_NAME(name_done)
PUSH_AS_NAME(name_wrong_type)
PUSH_AS_NAME(name_div_by_zero)
PUSH_AS_NAME(name_does_not_have)
PUSH_AS_NAME(name_out_of_bounds)

PUSH_AS_NAME(name_nulltype)
PUSH_AS_NAME(name_bool)
PUSH_AS_NAME(name_int)
PUSH_AS_NAME(name_sym)
PUSH_AS_NAME(name_arr)
PUSH_AS_NAME(name_obj)
PUSH_AS_NAME(name_str)
PUSH_AS_NAME(name_fun)
PUSH_AS_NAME(name_proc)
PUSH_AS_NAME(name_iter)
PUSH_AS_NAME(name_err)
PUSH_AS_NAME(name_type)


int fus_name_quote_action(struct fus_state_t *state){
    struct fus_value_t value;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value));
    return fus_arr_push(state->stack, value);
}


int fus_name_dup_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 1));
    return fus_arr_push(state->stack, fus_arr_get_last(state->stack));
}
int fus_name_drop_action(struct fus_state_t *state){
    return fus_arr_pop(state->stack, NULL);
}
int fus_name_swap_action(struct fus_state_t *state){
    return fus_arr_swap(state->stack);
}
int fus_name_nip_action(struct fus_state_t *state){
    return fus_arr_nip(state->stack);
}
int fus_name_tuck_action(struct fus_state_t *state){
    return fus_arr_tuck(state->stack);
}
int fus_name_over_action(struct fus_state_t *state){
    return fus_arr_over(state->stack);
}


int fus_name_typeof_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_mkarr_action(struct fus_state_t *state){
    struct fus_arr_t *a = fus_arr_create(state->fus->name_arr, 0);
    if(a == NULL)return 1;
    return fus_arr_push(state->stack, fus_value_arr(a));
}
int fus_name_mkobj_action(struct fus_state_t *state){
    struct fus_value_t value_keys;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_keys));
    ASSERT_TYPE(state->fus, value_keys, fus_value_is_arr)

    struct fus_arr_t *a = fus_obj_create(state->fus, value_keys.u.a);
    if(a == NULL)return 1;
    return fus_arr_push(state->stack, fus_value_arr(a));
}
int fus_name_mkfunlike_action(struct fus_state_t *state, struct fus_name_t *tag){
    struct fus_value_t value_upvars;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_upvars));
    ASSERT_TYPE(state->fus, value_upvars, fus_value_is_arr)

    struct fus_value_t value_code;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_code));
    ASSERT_TYPE(state->fus, value_code, fus_value_is_arr)

    if(tag == NULL){
        /* Get upvars */
        struct fus_arr_t *vars = fus_state_collect_upvars(state, value_upvars.u.a);
        if(vars == NULL)return 1;

        /* Push a new frame (scope), instead of creating a funlike object */
        RET_IF_NZ(fus_state_push_frame(state));
        fus_state_set_vars(state, vars);
        fus_state_set_code(state, value_code.u.a);
    }else{
        struct fus_arr_t *a = fus_state_mkfunlike(state, tag, value_code.u.a, value_upvars.u.a);
        if(a == NULL)return 1;
        RET_IF_NZ(fus_arr_push(state->stack, fus_value_arr(a)));
    }
    return 0;
}
int fus_name_scope_action(struct fus_state_t *state){
    return fus_name_mkfunlike_action(state, NULL);
}
int fus_name_mkfun_action(struct fus_state_t *state){
    return fus_name_mkfunlike_action(state, state->fus->name_fun);
}
int fus_name_mkproc_action(struct fus_state_t *state){
    return fus_name_mkfunlike_action(state, state->fus->name_proc);
}


int fus_name_has_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_keys_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_vals_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}


int fus_name_l_or_r_push_action(struct fus_state_t *state, bool is_l){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 2));
    struct fus_value_t value_x;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_x));
    struct fus_value_t value_arr = fus_arr_get_last(state->stack);
    if(!fus_value_is_arr(state->fus, value_arr)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        return 0;
    }
    RET_IF_NZ(fus_arr_mkunique(&value_arr.u.a));
    if(is_l){RET_IF_NZ(fus_arr_lpush(value_arr.u.a, value_x));}
    else{RET_IF_NZ(fus_arr_push(value_arr.u.a, value_x));}
    fus_arr_set_last(state->stack, value_arr);
    return 0;
}
int fus_name_push_action(struct fus_state_t *state){
    return fus_name_l_or_r_push_action(state, false);
}
int fus_name_comma_action(struct fus_state_t *state){
    /* alternate name for "push" */
    return fus_name_push_action(state);
}
int fus_name_l_or_r_pop_action(struct fus_state_t *state, bool is_l){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 1));
    struct fus_value_t value_arr = fus_arr_get_last(state->stack);
    if(!fus_value_is_arr(state->fus, value_arr)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        return fus_arr_push(state->stack, fus_value_name(state->fus->name_wrong_type));
    }
    RET_IF_NZ(fus_arr_mkunique(&value_arr.u.a));
    struct fus_value_t value_x;
    if(fus_arr_len(value_arr.u.a) > 0){
        if(is_l){RET_IF_NZ(fus_arr_lpop(value_arr.u.a, &value_x));}
        else{RET_IF_NZ(fus_arr_pop(value_arr.u.a, &value_x));}
        fus_arr_set_last(state->stack, value_arr);
    }else{
        value_x = fus_value_name(state->fus->name_out_of_bounds);
    }
    return fus_arr_push(state->stack, value_x);
}
int fus_name_pop_action(struct fus_state_t *state){
    return fus_name_l_or_r_pop_action(state, false);
}
int fus_name_lpush_action(struct fus_state_t *state){
    return fus_name_l_or_r_push_action(state, true);
}
int fus_name_lpop_action(struct fus_state_t *state){
    return fus_name_l_or_r_pop_action(state, true);
}


int fus_name_len_action(struct fus_state_t *state){
    UNARY_ARR_ACTION(state, value_arr)
    fus_arr_set_last(state->stack, fus_value_int(fus_arr_len(value_arr.u.a)));
    return 0;
}
int fus_name_find_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 2));
    struct fus_value_t value_x;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_x));
    struct fus_value_t value_arr = fus_arr_get_last(state->stack);
    if(!fus_value_is_arr(state->fus, value_arr)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        return 0;
    }

    int i = fus_arr_find(value_arr.u.a, value_x);
    if(i < 0){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_null));
    }else{
        fus_arr_set_last(state->stack, fus_value_int(i));
    }
    return 0;
}
int fus_name_concat_action(struct fus_state_t *state){
    BINARY_ARR_ACTION(state, value_arr1, value_arr2)
    RET_IF_NZ(fus_arr_mkunique(&value_arr1.u.a));
    RET_IF_NZ(fus_arr_extend(value_arr1.u.a, value_arr2.u.a));
    fus_arr_set_last(state->stack, value_arr1);
    return 0;
}
int fus_name_split_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 2));
    struct fus_value_t value_i;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_i));
    struct fus_value_t value_arr = fus_arr_get_last(state->stack);
    if(!fus_value_is_arr(state->fus, value_arr) || !fus_value_is_int(state->fus, value_i)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        return fus_arr_push(state->stack, fus_value_name(state->fus->name_wrong_type));
    }

    int i = value_i.u.i;
    struct fus_arr_t *slice0 = fus_arr_slice(value_arr.u.a, 0, i);
    if(slice0 == NULL)return 1;
    struct fus_arr_t *slice1 = fus_arr_slice(value_arr.u.a, i, fus_arr_len(value_arr.u.a) - i);
    if(slice1 == NULL)return 1;
    fus_arr_set_last(state->stack, fus_value_arr(slice0));
    return fus_arr_push(state->stack, fus_value_arr(slice1));
}
int fus_name_slice_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 3));
    struct fus_value_t value_ilen;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_ilen));
    struct fus_value_t value_i0;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_i0));
    struct fus_value_t value_arr = fus_arr_get_last(state->stack);
    if(!fus_value_is_arr(state->fus, value_arr) || !fus_value_is_int(state->fus, value_i0) || !fus_value_is_int(state->fus, value_ilen)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        return 0;
    }

    int i0 = value_i0.u.i;
    int ilen = value_ilen.u.i;
    if(i0 < 0 || i0 + ilen > fus_arr_len(value_arr.u.a)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_out_of_bounds));
        return 0;
    }

    /* TODO: decide what it means if ilen<0 ...right now it's equivalent to ilen==0.
    That's probably the best way to do it, really. */

    struct fus_arr_t *slice = fus_arr_slice(value_arr.u.a, i0, ilen);
    if(slice == NULL)return 1;
    fus_arr_set_last(state->stack, fus_value_arr(slice));
    return 0;
}


int fus_name_strlen_action(struct fus_state_t *state){
    UNARY_STR_ACTION(state, value_str)
    fus_arr_set_last(state->stack, fus_value_int(fus_str_len(value_str.u.s)));
    return 0;
}
int fus_name_strfind_action(struct fus_state_t *state){
    BINARY_STR_ACTION(state, value_str1, value_str2)
    int i = fus_str_find(value_str1.u.s, value_str2.u.s);
    fus_arr_set_last(state->stack, i < 0? fus_value_name(state->fus->name_null): fus_value_int(i));
    return 0;
}
int fus_name_strconcat_action(struct fus_state_t *state){
    BINARY_STR_ACTION(state, value_str1, value_str2)
    RET_IF_NZ(fus_str_mkunique(&value_str1.u.s));
    RET_IF_NZ(fus_str_extend(value_str1.u.s, value_str2.u.s));
    fus_arr_set_last(state->stack, value_str1);
    return 0;
}
int fus_name_strsplit_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 2));

    // struct fus_str_t *fus_str_slice(struct fus_str_t *s, int i0, int ilen);

    struct fus_value_t value_i;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_i));
    struct fus_value_t value_str = fus_arr_get_last(state->stack);

    if(!fus_value_is_str(state->fus, value_str) || !fus_value_is_int(state->fus, value_i)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        return fus_arr_push(state->stack, fus_value_name(state->fus->name_wrong_type));
    }

    int i = value_i.u.i;
    if(i < 0 || i > value_str.u.s->size){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_out_of_bounds));
        return fus_arr_push(state->stack, fus_value_name(state->fus->name_out_of_bounds));
    }

    struct fus_str_t *s_left = fus_str_slice(value_str.u.s, 0, i);
    if(s_left == NULL)return 1;
    struct fus_str_t *s_right = fus_str_slice(value_str.u.s, i, value_str.u.s->size - i);
    if(s_right == NULL)return 1;

    fus_arr_set_last(state->stack, fus_value_str(s_left));
    return fus_arr_push(state->stack, fus_value_str(s_right));
}
int fus_name_strslice_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 3));

    struct fus_value_t value_i0, value_ilen;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_ilen));
    RET_IF_NZ(fus_arr_pop(state->stack, &value_i0));
    struct fus_value_t value_str = fus_arr_get_last(state->stack);

    if(!fus_value_is_str(state->fus, value_str) || !fus_value_is_int(state->fus, value_i0) || !fus_value_is_int(state->fus, value_ilen)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        return 0;
    }

    int i0 = value_i0.u.i;
    int ilen = value_ilen.u.i;
    if(i0 < 0 || i0 + ilen > value_str.u.s->size){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_out_of_bounds));
        return 0;
    }

    struct fus_str_t *s = fus_str_slice(value_str.u.s, i0, ilen);
    if(s == NULL)return 1;
    fus_arr_set_last(state->stack, fus_value_str(s));
    return 0;
}


int fus_name_vars_action(struct fus_state_t *state){
    struct fus_value_t value_vars;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_vars));
    ASSERT_TYPE(state->fus, value_vars, fus_value_is_arr)
    return fus_obj_extend(state->vars, state->fus, value_vars.u.a);
}
int fus_name_rmvars_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_get_or_rip_action(struct fus_state_t *state, bool is_rip){
    /* Get key */
    struct fus_value_t value_key;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_key));
    ASSERT_TYPE(state->fus, value_key, fus_value_is_sym)

    /* Get value from var */
    struct fus_value_t value;
    if(is_rip){
        RET_IF_NZ(fus_obj_rip(state->vars, state->fus, value_key.u.name, &value));
    }else{
        RET_IF_NZ(fus_obj_get(state->vars, value_key.u.name, &value));
    }

    /* Push value onto stack */
    return fus_arr_push(state->stack, value);
}
int fus_name_get_action(struct fus_state_t *state){
    return fus_name_get_or_rip_action(state, false);
}
int fus_name_rip_action(struct fus_state_t *state){
    return fus_name_get_or_rip_action(state, true);
}
int fus_name_set_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 1));

    /* Get key */
    struct fus_value_t value_key;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_key));
    ASSERT_TYPE(state->fus, value_key, fus_value_is_sym)

    /* Pop value from stack */
    struct fus_value_t value;
    RET_IF_NZ(fus_arr_pop(state->stack, &value));

    /* Set var value */
    return fus_obj_set(state->vars, value_key.u.name, value);
}
int fus_name_get_or_rip_i_action(struct fus_state_t *state, bool is_rip){
    /* Get index */
    struct fus_value_t value_i;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_i));
    ASSERT_TYPE(state->fus, value_i, fus_value_is_int)

    /* Get value from var */
    struct fus_value_t value;
    if(is_rip){
        value = fus_obj_rip_i(state->vars, state->fus, value_i.u.i);
    }else{
        value = fus_obj_get_i(state->vars, value_i.u.i);
    }

    /* Push value onto stack */
    return fus_arr_push(state->stack, value);
}
int fus_name_get_i_action(struct fus_state_t *state){
    return fus_name_get_or_rip_i_action(state, false);
}
int fus_name_rip_i_action(struct fus_state_t *state){
    return fus_name_get_or_rip_i_action(state, true);
}
int fus_name_set_i_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 1));

    /* Get index */
    struct fus_value_t value_i;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_i));
    ASSERT_TYPE(state->fus, value_i, fus_value_is_int)

    /* Pop value from stack */
    struct fus_value_t value;
    RET_IF_NZ(fus_arr_pop(state->stack, &value));

    /* Set var value */
    fus_obj_set_i(state->vars, value_i.u.i, value);
    return 0;
}


int fus_name_obj_get_or_rip_X_action(struct fus_state_t *state, bool is_rip_action, bool is_i){
    /* The "_X" means... could be "" or "_i" */

    RET_IF_NZ(fus_arr_assert_len(state->stack, 1));

    /* Get key */
    struct fus_value_t value_key;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_key));
    if(is_i){ASSERT_TYPE(state->fus, value_key, fus_value_is_int)}
    else{ASSERT_TYPE(state->fus, value_key, fus_value_is_sym)}

    /* Get obj */
    struct fus_value_t value_obj = fus_arr_get_last(state->stack);
    if(!fus_value_is_obj(state->fus, value_obj)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        if(is_rip_action){
            RET_IF_NZ(fus_arr_push(state->stack, fus_value_name(state->fus->name_wrong_type)));
        }
        return 0;
    }
    if(is_rip_action)RET_IF_NZ(fus_arr_mkunique(&value_obj.u.a));

    /* Get/rip value from obj at key */
    struct fus_value_t value;
    if(is_i){
        if(is_rip_action)value = fus_obj_rip_i(value_obj.u.a, state->fus, value_key.u.i);
        else value = fus_obj_get_i(value_obj.u.a, value_key.u.i);
    }else{
        int e = is_rip_action
            ? fus_obj_rip(value_obj.u.a, state->fus, value_key.u.name, &value)
            : fus_obj_get(value_obj.u.a, value_key.u.name, &value);
        if(e != 0){
            value = fus_value_name(state->fus->name_does_not_have);
        }
    }

    /* Push/set value onto stack */
    if(is_rip_action){
        fus_arr_set_last(state->stack, value_obj);
        RET_IF_NZ(fus_arr_push(state->stack, value));
    }else{
        fus_arr_set_last(state->stack, value);
    }

    return 0;
}
int fus_name_obj_get_action(struct fus_state_t *state){
    return fus_name_obj_get_or_rip_X_action(state, false, false);
}
int fus_name_obj_rip_action(struct fus_state_t *state){
    return fus_name_obj_get_or_rip_X_action(state, true, false);
}
int fus_name_obj_get_i_action(struct fus_state_t *state){
    return fus_name_obj_get_or_rip_X_action(state, false, true);
}
int fus_name_obj_rip_i_action(struct fus_state_t *state){
    return fus_name_obj_get_or_rip_X_action(state, true, true);
}
int fus_name_obj_set_X_action(struct fus_state_t *state, bool is_i){
    /* The "_X" means... could be "" or "_i" */

    RET_IF_NZ(fus_arr_assert_len(state->stack, 2));

    /* Get key */
    struct fus_value_t value_key;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_key));
    if(is_i){ASSERT_TYPE(state->fus, value_key, fus_value_is_int)}
    else{ASSERT_TYPE(state->fus, value_key, fus_value_is_sym)}

    /* Pop value from stack */
    struct fus_value_t value;
    RET_IF_NZ(fus_arr_pop(state->stack, &value));

    /* Get obj */
    struct fus_value_t value_obj = fus_arr_get_last(state->stack);
    if(!fus_value_is_obj(state->fus, value_obj)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        return 0;
    }
    RET_IF_NZ(fus_arr_mkunique(&value_obj.u.a));

    /* Set obj value at key */
    if(is_i){
        fus_obj_set_i(value_obj.u.a, value_key.u.i, value);
    }else{
        int e = fus_obj_set(value_obj.u.a, value_key.u.name, value);
        if(e != 0){
            value_obj = fus_value_name(state->fus->name_does_not_have);
        }
    }

    /* Set value onto stack */
    fus_arr_set_last(state->stack, value_obj);

    return 0;
}
int fus_name_obj_set_action(struct fus_state_t *state){
    return fus_name_obj_set_X_action(state, false);
}
int fus_name_obj_set_i_action(struct fus_state_t *state){
    return fus_name_obj_set_X_action(state, true);
}


int fus_name_arr_get_or_rip_action(struct fus_state_t *state, bool is_rip_action){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 2));

    /* Get index */
    struct fus_value_t value_index;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_index));
    if(!fus_value_is_int(state->fus, value_index)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        if(is_rip_action){
            RET_IF_NZ(fus_arr_push(state->stack, fus_value_name(state->fus->name_wrong_type)));
        }
        return 0;
    }

    /* Get arr */
    struct fus_value_t value_arr = fus_arr_get_last(state->stack);
    if(!fus_value_is_arr(state->fus, value_arr)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        if(is_rip_action){
            RET_IF_NZ(fus_arr_push(state->stack, fus_value_name(state->fus->name_wrong_type)));
        }
        return 0;
    }
    if(is_rip_action)RET_IF_NZ(fus_arr_mkunique(&value_arr.u.a));

    /* Check whether index is within bounds */
    struct fus_value_t value;
    if(value_index.u.i < 0 || value_index.u.i >= fus_arr_len(value_arr.u.a)){
        value = fus_value_name(state->fus->name_out_of_bounds);
    }else{
        /* Get/rip value from arr at index */
        value = is_rip_action
            ? fus_arr_rip(value_arr.u.a, state->fus, value_index.u.i)
            : fus_arr_get(value_arr.u.a, value_index.u.i);
    }

    /* Push/set value onto stack */
    if(is_rip_action){
        fus_arr_set_last(state->stack, value_arr);
        RET_IF_NZ(fus_arr_push(state->stack, value));
    }else{
        fus_arr_set_last(state->stack, value);
    }

    return 0;
}
int fus_name_arr_get_action(struct fus_state_t *state){
    return fus_name_arr_get_or_rip_action(state, false);
}
int fus_name_arr_rip_action(struct fus_state_t *state){
    return fus_name_arr_get_or_rip_action(state, true);
}
int fus_name_arr_set_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 3));

    /* Get index */
    struct fus_value_t value_index;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_index));
    if(!fus_value_is_int(state->fus, value_index)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        return 0;
    }

    /* Pop value from stack */
    struct fus_value_t value;
    RET_IF_NZ(fus_arr_pop(state->stack, &value));

    /* Get arr */
    struct fus_value_t value_arr = fus_arr_get_last(state->stack);
    if(!fus_value_is_arr(state->fus, value_arr)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        return 0;
    }
    RET_IF_NZ(fus_arr_mkunique(&value_arr.u.a));

    /* Check whether index is within bounds */
    if(value_index.u.i < 0 || value_index.u.i >= fus_arr_len(value_arr.u.a)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_out_of_bounds));
    }else{
        /* Set arr value at index */
        fus_arr_set(value_arr.u.a, value_index.u.i, value);
        fus_arr_set_last(state->stack, value_arr);
    }

    return 0;
}


int fus_name_run_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 1));

    /* Get procedure */
    struct fus_value_t value_p;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_p));

    if(!fus_value_is_proc(state->fus, value_p)){
        return fus_arr_push(state->stack, fus_value_name(state->fus->name_wrong_type));
    }
    return fus_state_run_proc(state, value_p.u.a);
}
int fus_name_apply_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 2));

    /* Get value to be passed */
    struct fus_value_t value_x;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_x));

    /* Get function */
    struct fus_value_t value_f;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_f));

    if(!fus_value_is_fun(state->fus, value_f)){
        return fus_arr_push(state->stack, fus_value_name(state->fus->name_wrong_type));
    }
    return fus_state_apply_fun(state, value_f.u.a, value_x);
}
int fus_name_reverseapply_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 2));

    /* Get function */
    struct fus_value_t value_f;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_f));

    /* Get value to be passed */
    struct fus_value_t value_x;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_x));

    if(!fus_value_is_fun(state->fus, value_f)){
        return fus_arr_push(state->stack, fus_value_name(state->fus->name_wrong_type));
    }
    return fus_state_apply_fun(state, value_f.u.a, value_x);
}
int fus_name_methcall_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 1));

    /* Get key */
    struct fus_value_t value_key;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_key));
    ASSERT_TYPE(state->fus, value_key, fus_value_is_sym)

    /* Get obj */
    struct fus_value_t value_obj = fus_arr_get_last(state->stack);
    if(!fus_value_is_obj(state->fus, value_obj)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        return 0;
    }

    /* Get method from obj at key */
    struct fus_value_t value_meth;
    int e = fus_obj_get(value_obj.u.a, value_key.u.name, &value_meth);
    if(e != 0){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_does_not_have));
        return 0;
    }

    /* Check that method is a function */
    if(!fus_value_is_fun(state->fus, value_meth)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        return 0;
    }

    /* Remove object from stack */
    RET_IF_NZ(fus_arr_pop(state->stack, NULL));

    /* Apply method to object */
    return fus_state_apply_fun(state, value_meth.u.a, value_obj);
}
int fus_name_arg_action(struct fus_state_t *state){
    struct fus_arr_t *a = fus_state_as_funlike(state, state->fus->name_fun);
    if(a == NULL)return 1;
    return fus_state_pop_frame(state, fus_value_arr(a));
}
int fus_name_return_action(struct fus_state_t *state){
    struct fus_value_t value;
    RET_IF_NZ(fus_arr_pop(state->stack, &value));
    return fus_state_pop_frame(state, value);
}
int fus_name_yield_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 1));
    struct fus_arr_t *a = fus_state_as_funlike(state, state->fus->name_iter);
    if(a == NULL)return 1;
    return fus_state_pop_frame(state, fus_value_arr(a));
}
int fus_name_pause_action(struct fus_state_t *state){
    struct fus_arr_t *a = fus_state_as_funlike(state, state->fus->name_proc);
    if(a == NULL)return 1;
    return fus_state_pop_frame(state, fus_value_arr(a));
}
int fus_name_next_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 1));
    struct fus_value_t value_iter = fus_arr_get_last(state->stack);
    if(!fus_value_is_iter(state->fus, value_iter)){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_wrong_type));
        return 0;
    }
    RET_IF_NZ(fus_arr_mkunique(&value_iter.u.a));
    struct fus_value_t value;
    RET_IF_NZ(fus_fun_get_next(value_iter.u.a, state->fus, &value));
    fus_arr_set_last(state->stack, value_iter);
    return fus_arr_push(state->stack, value);
}


int fus_name_p_action(struct fus_state_t *state){
    struct fus_value_t value;
    RET_IF_NZ(fus_arr_pop(state->stack, &value));
    fus_value_show_recurse(stdout, value, 0); printf("\n"); return 0;
}
int fus_name_ps_action(struct fus_state_t *state){
    int n = fus_arr_len(state->stack);
    for(int i = 0; i < n; i++){
        fus_value_show_recurse(stdout, fus_arr_get(state->stack, i), 0); printf("\n");
    }
    return 0;
}
int fus_name_pv_action(struct fus_state_t *state){
    int n = fus_arr_len(state->vars);
    for(int i = 0; i < n; i += 2){
        fus_value_show_recurse(stdout, fus_arr_get(state->vars, i), 0);
        printf(" ='");
        fus_value_show_simple(stdout, fus_arr_get(state->vars, i+1));
        printf("\n");
    }
    return 0;
}
int fus_name_pall_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_ptrace_action(struct fus_state_t *state){
    fus_state_print_framestack_trace(stdout, state);
    return 0;
}
int fus_name_assert_action(struct fus_state_t *state){
    struct fus_value_t value;
    RET_IF_NZ(fus_arr_pop(state->stack, &value));
    bool is_bool = fus_value_is_bool(state->fus, value);
    if(!is_bool || value.u.name != state->fus->name_true){
        ERR_INFO();
        if(is_bool)fprintf(stderr, "Failed assertion\n");
        else{
            fprintf(stderr, "Failed assertion -- not a bool: ");
            fus_value_show_simple(stderr, value);
            fprintf(stderr, "\n");
        }
        return 2;
    }
    return 0;
}
int fus_name_raise_action(struct fus_state_t *state){
    struct fus_value_t value;
    RET_IF_NZ(fus_arr_pop(state->stack, &value));
    ERR_INFO();
    fprintf(stderr, "Raising: ");
    fus_value_show_recurse(stderr, value, 0);
    fprintf(stderr, "\n");
    return 2;
}


int fus_name_pos_action(struct fus_state_t *state){
    UNARY_INT_ACTION(state, value_x)
    fus_arr_set_last(state->stack, fus_value_int(+value_x.u.i));
    return 0;
}
int fus_name_neg_action(struct fus_state_t *state){
    UNARY_INT_ACTION(state, value_x)
    fus_arr_set_last(state->stack, fus_value_int(-value_x.u.i));
    return 0;
}
int fus_name_add_action(struct fus_state_t *state){
    BINARY_INT_ACTION(state, value_x, value_y)
    fus_arr_set_last(state->stack, fus_value_int(value_x.u.i + value_y.u.i));
    return 0;
}
int fus_name_sub_action(struct fus_state_t *state){
    BINARY_INT_ACTION(state, value_x, value_y)
    fus_arr_set_last(state->stack, fus_value_int(value_x.u.i - value_y.u.i));
    return 0;
}
int fus_name_mul_action(struct fus_state_t *state){
    BINARY_INT_ACTION(state, value_x, value_y)
    fus_arr_set_last(state->stack, fus_value_int(value_x.u.i * value_y.u.i));
    return 0;
}
int fus_name_div_action(struct fus_state_t *state){
    BINARY_INT_ACTION(state, value_x, value_y)
    if(value_y.u.i == 0){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_div_by_zero));
        return 0;
    }
    fus_arr_set_last(state->stack, fus_value_int(value_x.u.i / value_y.u.i));
    return 0;
}
int fus_name_mod_action(struct fus_state_t *state){
    BINARY_INT_ACTION(state, value_x, value_y)
    if(value_y.u.i == 0){
        fus_arr_set_last(state->stack, fus_value_name(state->fus->name_div_by_zero));
        return 0;
    }
    fus_arr_set_last(state->stack, fus_value_int(value_x.u.i % value_y.u.i));
    return 0;
}
int fus_name_eq_or_ne_action(struct fus_state_t *state, bool eq_action){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 2));
    struct fus_value_t value_y;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_y));
    struct fus_value_t value_x = fus_arr_get_last(state->stack);
    bool eq = fus_value_eq(value_x, value_y);
    if(!eq_action)eq = !eq;
    fus_arr_set_last(state->stack, fus_value_bool(state->fus, eq));
    return 0;
}
int fus_name_eq_action(struct fus_state_t *state){
    return fus_name_eq_or_ne_action(state, true);
}
int fus_name_ne_action(struct fus_state_t *state){
    return fus_name_eq_or_ne_action(state, false);
}
int fus_name_lt_action(struct fus_state_t *state){
    BINARY_INT_ACTION(state, value_x, value_y)
    fus_arr_set_last(state->stack, fus_value_bool(state->fus, value_x.u.i < value_y.u.i));
    return 0;
}
int fus_name_gt_action(struct fus_state_t *state){
    BINARY_INT_ACTION(state, value_x, value_y)
    fus_arr_set_last(state->stack, fus_value_bool(state->fus, value_x.u.i > value_y.u.i));
    return 0;
}
int fus_name_le_action(struct fus_state_t *state){
    BINARY_INT_ACTION(state, value_x, value_y)
    fus_arr_set_last(state->stack, fus_value_bool(state->fus, value_x.u.i <= value_y.u.i));
    return 0;
}
int fus_name_ge_action(struct fus_state_t *state){
    BINARY_INT_ACTION(state, value_x, value_y)
    fus_arr_set_last(state->stack, fus_value_bool(state->fus, value_x.u.i >= value_y.u.i));
    return 0;
}


int fus_name_not_action(struct fus_state_t *state){
    UNARY_BOOL_ACTION(state, value_x)
    fus_arr_set_last(state->stack, fus_value_bool(state->fus,
        value_x.u.name != state->fus->name_true));
    return 0;
}
int fus_name_and_action(struct fus_state_t *state){
    BINARY_BOOL_ACTION(state, value_x, value_y)
    fus_arr_set_last(state->stack, fus_value_bool(state->fus,
        value_x.u.name == state->fus->name_true && value_y.u.name == state->fus->name_true));
    return 0;
}
int fus_name_or_action(struct fus_state_t *state){
    BINARY_BOOL_ACTION(state, value_x, value_y)
    fus_arr_set_last(state->stack, fus_value_bool(state->fus,
        value_x.u.name == state->fus->name_true || value_y.u.name == state->fus->name_true));
    return 0;
}


int fus_name_do_action(struct fus_state_t *state){
    struct fus_value_t value_code;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_code));
    ASSERT_TYPE(state->fus, value_code, fus_value_is_arr)
    RET_IF_NZ(fus_state_push_code(state, value_code.u.a));
    return 0;
}
int fus_name_while_action(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_assert_len(state->stack, 1));
    struct fus_value_t value_cond;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_cond));
    bool cond = true;
    if(!fus_value_is_bool(state->fus, value_cond)){
        ERR_INFO();
        fprintf(stderr, "Expected bool, got: ");
        fus_value_show_simple(stderr, value_cond);
        fprintf(stderr, "\n");
        cond = false;
    }else{
        cond = value_cond.u.name == state->fus->name_true;
    }
    if(!cond){
        RET_IF_NZ(fus_state_pop_code(state));
    }
    return 0;
}
int fus_name_break_action(struct fus_state_t *state){
    struct fus_value_t value_n;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_n));
    ASSERT_TYPE(state->fus, value_n, fus_value_is_int)

    int n = value_n.u.i;
    for(int i = 0; i < n; i++){
        RET_IF_NZ(fus_state_pop_code(state));
    }
    return 0;
}
int fus_name_continue_action(struct fus_state_t *state){
    struct fus_value_t value_n;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_n));
    ASSERT_TYPE(state->fus, value_n, fus_value_is_int)

    int n = value_n.u.i;
    for(int i = 0; i < n; i++){
        RET_IF_NZ(fus_state_pop_code(state));
    }
    state->code_i = 0;
    return 0;
}
int fus_name_loop_action(struct fus_state_t *state){
    state->code_i = 0;
    return 0;
}
int fus_name_ifthen_action(struct fus_state_t *state){
    struct fus_value_t value_then;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_then));
    ASSERT_TYPE(state->fus, value_then, fus_value_is_arr)

    RET_IF_NZ(fus_arr_assert_len(state->stack, 1));
    struct fus_value_t value_cond;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_cond));
    if(fus_value_is_true(state->fus, value_cond)){
        return fus_state_push_code(state, value_then.u.a);
    }
    return 0;
}
int fus_name_ifthenelse_action(struct fus_state_t *state){
    struct fus_value_t value_then, value_else;
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_then));
    RET_IF_NZ(fus_state_get_action(state, true, NULL, &value_else));
    ASSERT_TYPE(state->fus, value_then, fus_value_is_arr)
    ASSERT_TYPE(state->fus, value_else, fus_value_is_arr)

    RET_IF_NZ(fus_arr_assert_len(state->stack, 1));
    struct fus_value_t value_cond;
    RET_IF_NZ(fus_arr_pop(state->stack, &value_cond));
    if(fus_value_is_true(state->fus, value_cond)){
        return fus_state_push_code(state, value_then.u.a);
    }else{
        return fus_state_push_code(state, value_else.u.a);
    }
}



int fus_name_module_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED_MODULES()
}
int fus_name_contains_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED_MODULES()
}
int fus_name_import_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED_MODULES()
}
int fus_name_def_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED_MODULES()
}
int fus_name_setref_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED_MODULES()
}
int fus_name_getref_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
