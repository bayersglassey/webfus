
#include "fus.h"

struct fus_arr_t *fus_obj_create(struct fus_t *fus, struct fus_arr_t *keys){
    int n_keys = fus_arr_len(keys);
    struct fus_arr_t *a = fus_arr_create(fus->name_obj, n_keys * 2);
    if(a == NULL)return NULL;

    struct fus_value_t *value_ptr = &a->values[a->values_start];
    int key_i = 0;
    for(int i = 0; i < n_keys; i++){
        struct fus_value_t value = fus_arr_get(keys, i);
        if(value.type != FUS_TYPE_NAME){
            ERR_INFO();
            fprintf(stderr, "One of the keys isn't a name: ");
            fus_value_show_simple(stderr, value);
            fprintf(stderr, "\n");
            return NULL;
        }
        value_ptr[0] = value;
        value_ptr[1] = fus_value_name(fus->name_null);
        value_ptr += 2;
    }
    return a;
}

int fus_obj_get(struct fus_arr_t *a, struct fus_name_t *name, struct fus_value_t *value_ptr){
    for(int i = a->values_start; i < a->values_end; i += 2){
        if(a->values[i].u.name == name){
            if(value_ptr != NULL)*value_ptr = a->values[i + 1];
            return 0;
        }
    }
    return 2;
}

int fus_obj_rip(struct fus_arr_t *a, struct fus_t *fus, struct fus_name_t *name, struct fus_value_t *value_ptr){
    for(int i = a->values_start; i < a->values_end; i += 2){
        if(a->values[i].u.name == name){
            if(value_ptr != NULL)*value_ptr = a->values[i + 1];
            fus_value_detach(a->values[i+1], value_ptr == NULL);
            a->values[i+1] = fus_value_name(fus->name_null);
            return 0;
        }
    }
    return 2;
}

int fus_obj_set(struct fus_arr_t *a, struct fus_name_t *name, struct fus_value_t value){
    for(int i = a->values_start; i < a->values_end; i += 2){
        if(a->values[i].u.name == name){
            fus_value_attach(value);
            fus_value_detach(a->values[i+1], true);
            a->values[i+1] = value;
            return 0;
        }
    }
    return 2;
}

