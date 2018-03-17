
#include "fus.h"

int fus_code_compile(struct fus_arr_t *code, struct fus_t *fus, struct fus_arr_t **compiled_code_ptr){
    int code_len = fus_arr_len(code);
    struct fus_arr_t *compiled_code = fus_arr_create(code->tag, code_len);

    /* TODO: Make a "vars" obj, "stack" arr, track them as we look @ the code,
    use them to compile e.g. name_get to name_get_i */

    for(int i = 0; i < code_len; i++){
        struct fus_value_t value_action = fus_arr_get(code, i);
        if(value_action.type == FUS_TYPE_NAME){
            if(value_action.u.name == fus->name_get){
            }
        }
        fus_arr_set(compiled_code, i, value_action);
    }

    *compiled_code_ptr = compiled_code;
    return 0;
}

