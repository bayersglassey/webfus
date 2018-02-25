
#include "fus.h"


#define FUS_OP_NOCLOBBER(NAME, TOKEN) int fus_##NAME##_action(struct fus_state_t *state){return 0;}
#define FUS_OP(NAME, TOKEN) FUS_OP_NOCLOBBER(name_##NAME, TOKEN)
#define FUS_NAME(NAME) FUS_OP(NAME, #NAME)
#include "names.h"
#undef FUS_NAME
#undef FUS_OP
#undef FUS_OP_NOCLOBBER

/*
int fus_name_dup_action(struct fus_state_t *state){
    struct fus_value_t x = fus_arr_get(state->stack, 0);
    RET_IF_NZ(fus_arr_mkunique(&state->stack));
    RET_IF_NZ(fus_arr_push(state->stack, x));
    return 0;
}
*/
