
#include "fus.h"

#define PUSH_AS_IS(NAME) \
    int fus_##NAME##_action(struct fus_state_t *state){ \
        RET_IF_NZ(fus_arr_push(state->stack, \
            fus_value_name(state->fus->NAME))); \
        return 0; \
    }

#define NOT_YET_IMPLEMENTED() ERR_INFO(); fprintf(stderr, "Not yet implemented\n"); return 2;


PUSH_AS_IS(name_null)
PUSH_AS_IS(name_true)
PUSH_AS_IS(name_false)
PUSH_AS_IS(name_done)
PUSH_AS_IS(name_div_by_zero)
PUSH_AS_IS(name_does_not_have)
PUSH_AS_IS(name_out_of_bounds)

PUSH_AS_IS(name_nulltype)
PUSH_AS_IS(name_bool)
PUSH_AS_IS(name_int)
PUSH_AS_IS(name_arr)
PUSH_AS_IS(name_obj)
PUSH_AS_IS(name_str)
PUSH_AS_IS(name_fun)
PUSH_AS_IS(name_iter)
PUSH_AS_IS(name_err)
PUSH_AS_IS(name_type)


int fus_name_dup_action(struct fus_state_t *state){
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
    NOT_YET_IMPLEMENTED()
}
int fus_name_mkobj_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_mkfun_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_mkiter_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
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


int fus_name_len_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_indexof_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_concat_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_substr_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_split_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_push_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_comma_action(struct fus_state_t *state){
    /* alternate name for "push" */
    return fus_name_push_action(state);
}
int fus_name_pop_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_lpush_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_lpop_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}


int fus_name_get_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_set_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_obj_get_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_obj_set_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_arr_get_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_arr_set_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}


int fus_name_apply_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_methcall_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_arg_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_return_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_yield_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_next_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}


int fus_name_p_action(struct fus_state_t *state){
    struct fus_value_t value;
    RET_IF_NZ(fus_arr_pop(state->stack, &value));
    fus_value_show_recurse(value, 0); printf("\n"); return 0;
}
int fus_name_ps_action(struct fus_state_t *state){
    int n = fus_arr_len(state->stack);
    for(int i = 0; i < n; i++){
        fus_value_show_recurse(fus_arr_get(state->stack, i), 0); printf("\n");
    }
    return 0;
}
int fus_name_pv_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_pall_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_assert_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_raise_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_import_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}


int fus_name_pos_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_neg_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_add_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_sub_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_mul_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_div_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_mod_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_eq_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_ne_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_lt_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_gt_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_le_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_ge_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}


int fus_name_not_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_and_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_or_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}


int fus_name_do_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_while_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_break_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_continue_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_loop_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_ifthen_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}
int fus_name_ifthenelse_action(struct fus_state_t *state){
    NOT_YET_IMPLEMENTED()
}

