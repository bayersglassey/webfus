#ifndef _FUS_STATE_H_
#define _FUS_STATE_H_

#include "fus.h"

#define FUS_CALLSTACK_ENTRY_SIZE   2
#define FUS_FRAMESTACK_ENTRY_SIZE  5

struct fus_state_t {
    bool debug;
    struct fus_t *fus;

    struct fus_arr_t *stack;
    struct fus_arr_t *vars;
    struct fus_arr_t *code;
    int code_i;
    struct fus_arr_t *callstack;

    struct fus_arr_t *framestack;
};

struct fus_state_t *fus_state_create(struct fus_t *fus);
int fus_state_set_stack(struct fus_state_t *state, struct fus_arr_t *stack);
int fus_state_set_vars(struct fus_state_t *state, struct fus_arr_t *vars);
int fus_state_set_code(struct fus_state_t *state, struct fus_arr_t *code);
int fus_state_set_code_i(struct fus_state_t *state, int code_i);
int fus_state_set_callstack(struct fus_state_t *state, struct fus_arr_t *callstack);

void fus_state_print_framestack_trace(FILE *f, struct fus_state_t *state);

int fus_state_load_code(struct fus_state_t *state, struct fus_arr_t *code);
int fus_state_push_code(struct fus_state_t *state, struct fus_arr_t *code);
int fus_state_pop_code(struct fus_state_t *state);

int fus_state_clear_frame(struct fus_state_t *state);
int fus_state_push_frame(struct fus_state_t *state);
int fus_state_pop_frame(struct fus_state_t *state, struct fus_value_t ret);
int fus_state_run_proc(struct fus_state_t *state, struct fus_arr_t *p);
int fus_state_apply_fun(struct fus_state_t *state, struct fus_arr_t *f, struct fus_value_t x);

struct fus_arr_t *fus_state_as_funlike(struct fus_state_t *state, struct fus_name_t *tag);
struct fus_arr_t *fus_state_collect_upvars(struct fus_state_t *state, struct fus_arr_t *upvars);
struct fus_arr_t *fus_state_mkfunlike(struct fus_state_t *state, struct fus_name_t *tag, struct fus_arr_t *code, struct fus_arr_t *upvars);
int fus_state_load_funlike(struct fus_state_t *state, struct fus_arr_t *a);

int fus_state_get_action(struct fus_state_t *state, bool local, bool *stop_ptr, struct fus_value_t *action_ptr);
int fus_state_run(struct fus_state_t *state);
int fus_state_step(struct fus_state_t *state, bool *stop_ptr);

#endif