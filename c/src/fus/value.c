
#include "fus.h"

void fus_value_attach(struct fus_value_t value){
    switch(value.type){
        case FUS_TYPE_STRING: fus_str_attach(value.u.s); break;
        case FUS_TYPE_ARRAY: fus_arr_attach(value.u.a); break;
        default: break;
    }
}

void fus_value_detach(struct fus_value_t value, bool free_when_refcount_zero){
    switch(value.type){
        case FUS_TYPE_STRING: fus_str_detach(value.u.s, free_when_refcount_zero); break;
        case FUS_TYPE_ARRAY: fus_arr_detach(value.u.a, free_when_refcount_zero); break;
        default: break;
    }
}
