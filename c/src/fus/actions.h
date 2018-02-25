#ifndef _FUS_ACTIONS_H_
#define _FUS_ACTIONS_H_


#include "fus.h"


typedef int fus_name_action(struct fus_state_t *state);


#define FUS_OP_NOCLOBBER(NAME, TOKEN) fus_name_action fus_##NAME##_action;
#define FUS_OP(NAME, TOKEN) FUS_OP_NOCLOBBER(name_##NAME, TOKEN)
#define FUS_NAME(NAME) FUS_OP(NAME, #NAME)
#include "names.h"
#undef FUS_NAME
#undef FUS_OP
#undef FUS_OP_NOCLOBBER


#endif