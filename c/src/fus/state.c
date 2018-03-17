
#include "fus.h"

/*

    NOTE: A state's stack, vars, code, callstack should all be unique
    (refcount == 1) at all times.
    This way, we can modify them without having to call mkunique all the time.

*/


struct fus_state_t *fus_state_create(struct fus_t *fus){
    struct fus_state_t *state = malloc(sizeof(*state));
    if(state == NULL)return NULL;

    state->debug = false;
    state->fus = fus;

    state->stack = NULL;
    state->vars = NULL;
    state->code = NULL;
    state->code_i = 0;
    state->callstack = NULL;
    RET_NULL_IF_NZ(fus_state_clear_frame(state));

    state->framestack = fus_arr_create(fus->name_arr, 0);
    if(state->framestack == NULL)return NULL;
    fus_arr_attach(state->framestack);

    /* Push a new frame; the original one is the "root" frame.
    We never expect to run any code in it; it's just there to receive returned
    values from the frame we're about to push.
    That's how "syscalls" will be done, and file imports returning a single
    value, etc. */
    RET_NULL_IF_NZ(fus_state_push_frame(state));

    return state;
}

int fus_state_set_stack(struct fus_state_t *state, struct fus_arr_t *stack){
    fus_arr_detach(state->stack, true);
    RET_IF_NZ(fus_arr_mkunique(&stack));
    state->stack = stack;
    return 0;
}

int fus_state_set_vars(struct fus_state_t *state, struct fus_arr_t *vars){
    fus_arr_detach(state->vars, true);
    RET_IF_NZ(fus_arr_mkunique(&vars));
    state->vars = vars;
    return 0;
}

int fus_state_set_code(struct fus_state_t *state, struct fus_arr_t *code){
    fus_arr_detach(state->code, true);
    RET_IF_NZ(fus_arr_mkunique(&code));
    state->code = code;
    return 0;
}

int fus_state_set_code_i(struct fus_state_t *state, int code_i){
    state->code_i = code_i;
    return 0;
}

int fus_state_set_callstack(struct fus_state_t *state, struct fus_arr_t *callstack){
    fus_arr_detach(state->callstack, true);
    RET_IF_NZ(fus_arr_mkunique(&callstack));
    state->callstack = callstack;
    return 0;
}


/* TRACE PRINTING */

void fus_state_print_call_trace(FILE *f, int depth, struct fus_arr_t *code, int code_i){
    int code_len = fus_arr_len(code);

    print_tabs(f, depth);
    fprintf(f, "# Call:\n");

    {
        print_tabs(f, depth);
        int i0 = INT_MAX(0, code_i - 10);
        int i1 = code_i - 1;
        for(int i = i0; i < i1; i++){
            if(i > i0)fprintf(f, " ");
            fus_value_show_simple(f, fus_arr_get(code, i));
        }
        fprintf(f, "\n");
    }

    print_tabs(f, depth);
    if(code_i <= code_len){
        fus_value_show_simple(f, fus_arr_get(code, code_i - 1));
        fprintf(f, "   ### HERE\n");
    }else{
        fprintf(f, "### END\n");
    }

    {
        print_tabs(f, depth);
        int i0 = code_i;
        int i1 = INT_MIN(code_len, code_i + 10);
        for(int i = i0; i < i1; i++){
            if(i > i0)fprintf(f, " ");
            fus_value_show_simple(f, fus_arr_get(code, i));
        }
        fprintf(f, "\n");
    }
}

void fus_state_print_frame_trace(FILE *f, int depth, struct fus_arr_t *code, int code_i, struct fus_arr_t *callstack){
    print_tabs(f, depth);
    fprintf(f, "# Frame:\n");

    int callstack_len = fus_arr_len(callstack);
    for(int i = 0; i < callstack_len; i += FUS_CALLSTACK_ENTRY_SIZE){
        int j = i / FUS_CALLSTACK_ENTRY_SIZE;
        struct fus_value_t value_code = fus_arr_get(callstack, i + 0);
        struct fus_value_t value_code_i = fus_arr_get(callstack, i + 1);

        fprintf(f, "\n");
        fus_state_print_call_trace(f, depth + 1 + j, value_code.u.a, value_code_i.u.i);
    }

    fprintf(f, "\n");
    fus_state_print_call_trace(f, depth + 1 + callstack_len / FUS_CALLSTACK_ENTRY_SIZE, code, code_i);
}

void fus_state_print_framestack_trace(FILE *f, struct fus_state_t *state){
    int framestack_len = fus_arr_len(state->framestack);
    for(int i = 0; i < framestack_len; i += FUS_FRAMESTACK_ENTRY_SIZE){
        struct fus_value_t value_stack = fus_arr_get(state->framestack, i + 0);
        struct fus_value_t value_vars = fus_arr_get(state->framestack, i + 1);
        struct fus_value_t value_code = fus_arr_get(state->framestack, i + 2);
        struct fus_value_t value_code_i = fus_arr_get(state->framestack, i + 3);
        struct fus_value_t value_callstack = fus_arr_get(state->framestack, i + 4);

        fus_state_print_frame_trace(f, 0, value_code.u.a, value_code_i.u.i, value_callstack.u.a);

        fprintf(f, "\n");
    }

    fus_state_print_frame_trace(f, 0, state->code, state->code_i, state->callstack);
}


/* CODE */

int fus_state_load_code(struct fus_state_t *state, struct fus_arr_t *code){
    RET_IF_NZ(fus_arr_extend(state->code, code));
    return 0;
}

int fus_state_push_code(struct fus_state_t *state, struct fus_arr_t *code){
    RET_IF_NZ(fus_arr_push(state->callstack, fus_value_arr(state->code)));
    RET_IF_NZ(fus_arr_push(state->callstack, fus_value_int(state->code_i)));
    RET_IF_NZ(fus_state_set_code(state, code));
    state->code_i = 0;
    return 0;
}

int fus_state_pop_code(struct fus_state_t *state){
    if(fus_arr_len(state->callstack) > 0){
        struct fus_value_t value_code;
        struct fus_value_t value_code_i;
        RET_IF_NZ(fus_arr_pop(state->callstack, &value_code_i));
        RET_IF_NZ(fus_arr_pop(state->callstack, &value_code));
        RET_IF_NZ(fus_state_set_code(state, value_code.u.a));
        state->code_i = value_code_i.u.i;
    }else{
        state->code_i = fus_arr_len(state->code);
    }
    return 0;
}


/* FRAME */

int fus_state_clear_frame(struct fus_state_t *state){
    struct fus_name_t *name_arr = state->fus->name_arr;
    struct fus_name_t *name_obj = state->fus->name_obj;

    struct fus_arr_t *stack = fus_arr_create(name_arr, 0);
    if(stack == NULL)return 1;
    struct fus_arr_t *vars = fus_arr_create(name_obj, 0);
    if(vars == NULL)return 1;
    struct fus_arr_t *code = fus_arr_create(name_arr, 0);
    if(code == NULL)return 1;
    struct fus_arr_t *callstack = fus_arr_create(name_arr, 0);
    if(callstack == NULL)return 1;

    RET_IF_NZ(fus_state_set_stack(state, stack));
    RET_IF_NZ(fus_state_set_vars(state, vars));
    RET_IF_NZ(fus_state_set_code(state, code));
    RET_IF_NZ(fus_state_set_callstack(state, callstack));

    state->code_i = 0;
    return 0;
}

int fus_state_push_frame(struct fus_state_t *state){
    RET_IF_NZ(fus_arr_push(state->framestack, fus_value_arr(state->stack)));
    RET_IF_NZ(fus_arr_push(state->framestack, fus_value_arr(state->vars)));
    RET_IF_NZ(fus_arr_push(state->framestack, fus_value_arr(state->code)));
    RET_IF_NZ(fus_arr_push(state->framestack, fus_value_int(state->code_i)));
    RET_IF_NZ(fus_arr_push(state->framestack, fus_value_arr(state->callstack)));
    RET_IF_NZ(fus_state_clear_frame(state));
    return 0;
}

int fus_state_pop_frame(struct fus_state_t *state, struct fus_value_t ret){
    struct fus_value_t value_stack, value_vars, value_code, value_code_i, value_callstack;
    RET_IF_NZ(fus_arr_pop(state->framestack, &value_callstack));
    RET_IF_NZ(fus_arr_pop(state->framestack, &value_code_i));
    RET_IF_NZ(fus_arr_pop(state->framestack, &value_code));
    RET_IF_NZ(fus_arr_pop(state->framestack, &value_vars));
    RET_IF_NZ(fus_arr_pop(state->framestack, &value_stack));

    RET_IF_NZ(fus_state_set_stack(state, value_stack.u.a));
    RET_IF_NZ(fus_state_set_vars(state, value_vars.u.a));
    RET_IF_NZ(fus_state_set_code(state, value_code.u.a));
    RET_IF_NZ(fus_state_set_code_i(state, value_code_i.u.i));
    RET_IF_NZ(fus_state_set_callstack(state, value_callstack.u.a));

    RET_IF_NZ(fus_arr_push(state->stack, ret));
    return 0;
}

int fus_state_run_proc(struct fus_state_t *state, struct fus_arr_t *p){
    RET_IF_NZ(fus_state_push_frame(state));
    return fus_state_load_funlike(state, p);
}

int fus_state_apply_fun(struct fus_state_t *state, struct fus_arr_t *f, struct fus_value_t x){
    RET_IF_NZ(fus_state_push_frame(state));
    RET_IF_NZ(fus_state_load_funlike(state, f));
    return fus_arr_push(state->stack, x);
}


/* FUNLIKES (FUN, PROC, ITER) */

struct fus_arr_t *fus_state_as_funlike(struct fus_state_t *state, struct fus_name_t *tag){
    /* Creates a funlike based on state's current frame.
    NOTE: resulting funlike will own its stack, vars, etc.
    So state's current frame needs to be popped immediately after using this function,
    since state always assumes its frames' stacks, vars, etc are unique. */
    struct fus_arr_t *a = fus_fun_create(state->fus, tag, state->stack, state->vars, state->code, state->code_i, state->callstack);
    return a;
}

struct fus_arr_t *fus_state_collect_upvars(struct fus_state_t *state, struct fus_arr_t *upvars){
    struct fus_arr_t *vars = fus_obj_create(state->fus, upvars);
    if(vars == NULL)return NULL;
    int n_upvars = fus_arr_len(upvars);
    for(int i = 0; i < n_upvars; i++){
        struct fus_value_t value_key = fus_arr_get(upvars, i);
        struct fus_value_t value_val;
        int e = fus_obj_get(state->vars, value_key.u.name, &value_val);
        if(e != 0){
            ERR_INFO();
            fprintf(stderr, "Could not find upvar: ");
            fus_value_show_simple(stderr, value_key);
            fprintf(stderr, "\n");
            return NULL;
        }
        fus_obj_set_i(vars, i, value_val);
    }
    return vars;
}

struct fus_arr_t *fus_state_mkfunlike(struct fus_state_t *state, struct fus_name_t *tag, struct fus_arr_t *code, struct fus_arr_t *upvars){
    /* create the funlike's "vars" obj */
    struct fus_arr_t *vars = fus_state_collect_upvars(state, upvars);
    if(vars == NULL)return NULL;

    /* create the funlike */
    struct fus_arr_t *a = fus_fun_create(state->fus, tag, NULL, vars, code, 0, NULL);
    return a;
}

int fus_state_load_funlike(struct fus_state_t *state, struct fus_arr_t *a){
    RET_IF_NZ(fus_state_set_stack(state, fus_arr_get(a, FUS_FUN_FIELD_STACK).u.a));
    RET_IF_NZ(fus_state_set_vars(state, fus_arr_get(a, FUS_FUN_FIELD_VARS).u.a));
    RET_IF_NZ(fus_state_set_code(state, fus_arr_get(a, FUS_FUN_FIELD_CODE).u.a));
    RET_IF_NZ(fus_state_set_code_i(state, fus_arr_get(a, FUS_FUN_FIELD_CODE_I).u.i));
    RET_IF_NZ(fus_state_set_callstack(state, fus_arr_get(a, FUS_FUN_FIELD_CALLSTACK).u.a));
    return 0;
}


/* EXECUTION */

int fus_state_get_action(struct fus_state_t *state, bool local, bool *stop_ptr, struct fus_value_t *action_ptr){
    if(!local){
        while(state->code_i >= fus_arr_len(state->code)){
            if(fus_arr_len(state->callstack) > 0){
                RET_IF_NZ(fus_state_pop_code(state));
            }else if(fus_arr_len(state->framestack) > 0){
                struct fus_value_t ret;
                RET_IF_NZ(fus_arr_pop(state->stack, &ret));
                RET_IF_NZ(fus_state_pop_frame(state, ret));
            }else{
                *stop_ptr = true;
                return 0;
            }
        }
    }

    int code_i = state->code_i;
    int code_len = fus_arr_len(state->code);
    if(code_i < 0 || code_i >= code_len){
        ERR_INFO();
        fprintf(stderr, "code_i out of bounds: %i / %i\n", code_i, code_len);
        return 2;
    }
    struct fus_value_t action = fus_arr_get(state->code, code_i);
    state->code_i++;
    *action_ptr = action;
    return 0;
}

int fus_state_run(struct fus_state_t *state){
    while(1){
        bool stop = false;
        int e = fus_state_step(state, &stop);
        if(e != 0){
            ERR_INFO(); fprintf(stderr, "Caught error code %i at:\n", e);
            fus_state_print_framestack_trace(stderr, state);
            return e;
        }
        if(stop)break;
    }
    return 0;
}

int fus_state_step(struct fus_state_t *state, bool *stop_ptr){
    bool stop = false;
    struct fus_value_t value_action;
    RET_IF_NZ(fus_state_get_action(state, false, &stop, &value_action));
    if(stop){
        *stop_ptr = true;
        return 0;
    }

    if(state->debug){
        printf("GOT ACTION: ");
        fus_value_show_simple(stdout, value_action);
        printf("\n");
    }

    int type = value_action.type;
    switch(type){
        case FUS_TYPE_SYM: {
            fus_name_action *action = value_action.u.name->action;
            if(action == NULL){
                ERR_INFO();
                fprintf(stderr, "Tried to execute a sym without an action\n");
                fus_value_show_simple(stderr, value_action);
                return 2;
            }
            RET_IF_NZ((*action)(state));
            break;
        }
        case FUS_TYPE_NAME:
            ERR_INFO();
            fprintf(stderr, "Tried to execute a name literal, which isn't allowed (for now).\n");
            fus_value_show_simple(stderr, value_action);
            return 2;
        case FUS_TYPE_INT:
        case FUS_TYPE_STR:
            RET_IF_NZ(fus_arr_push(state->stack, value_action));
            break;
        case FUS_TYPE_ARR:
            ERR_INFO();
            fprintf(stderr, "Tried to execute an array literal, which isn't allowed (for now).\n");
            fus_value_show_recurse(stderr, value_action, 1);
            return 2;
        default:
            ERR_INFO();
            fprintf(stderr, "Unrecognized value type: %i\n", type);
            return 2;
    }
    return 0;
}

