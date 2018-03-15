
#include "fus.h"

int fus_obj_add(struct fus_arr_t *a, struct fus_name_t *key, struct fus_value_t value){
    int old_values_end = a->values_end;
    int new_values_end = old_values_end + 2;
    while(new_values_end >= a->values_size){
        RET_IF_NZ(fus_arr_expand(a, false));
    }
    a->values_end = new_values_end;

    int a_len = fus_arr_len(a);
    fus_arr_set(a, a_len - 2, fus_value_name(key));
    fus_arr_set(a, a_len - 1, value);
    return 0;
}

int _fus_obj_add_keys(struct fus_arr_t *a, struct fus_t *fus, struct fus_arr_t *keys, int offset){
    /* This function is basically "private" to obj.c.
    Caller should guarantee that array's length is correct.
    Also, this function writes to a->values without checking for refcounts:
    it's expected that we just resized a->values. */

    struct fus_value_t *value_ptr = &a->values[a->values_start + offset];
    int n_keys = fus_arr_len(keys);
    for(int i = 0; i < n_keys; i++){
        struct fus_value_t value = fus_arr_get(keys, i);
        if(value.type != FUS_TYPE_NAME){
            ERR_INFO();
            fprintf(stderr, "One of the keys isn't a name: ");
            fus_value_show_simple(stderr, value);
            fprintf(stderr, "\n");
            return 2;
        }
        value_ptr[0] = value;
        value_ptr[1] = fus_value_name(fus->name_null);
        value_ptr += 2;
    }
    return 0;
}

struct fus_arr_t *fus_obj_create(struct fus_t *fus, struct fus_arr_t *keys){
    int n_keys = fus_arr_len(keys);
    struct fus_arr_t *a = fus_arr_create(fus->name_obj, n_keys * 2);
    if(a == NULL)return NULL;
    RET_NULL_IF_NZ(_fus_obj_add_keys(a, fus, keys, 0));
    return a;
}

int fus_obj_extend(struct fus_arr_t *a, struct fus_t *fus, struct fus_arr_t *keys){
    int n_keys = fus_arr_len(keys);
    int old_values_end = a->values_end;
    int new_values_end = old_values_end + n_keys * 2;
    while(new_values_end >= a->values_size){
        RET_IF_NZ(fus_arr_expand(a, false));
    }
    a->values_end = new_values_end;
    return _fus_obj_add_keys(a, fus, keys, old_values_end);
}

int fus_obj_get(struct fus_arr_t *a, struct fus_name_t *name, struct fus_value_t *value_ptr){
    /* We search backwards from the end so that obj keys can be pushed and popped,
    which can be used to implement variable scoping (if variables are implemented as
    an obj) */
    for(int i = a->values_end-1-1; i >= a->values_start; i -= 2){
        if(a->values[i].u.name == name){
            if(value_ptr != NULL)*value_ptr = a->values[i + 1];
            return 0;
        }
    }
    return 2;
}

int fus_obj_rip(struct fus_arr_t *a, struct fus_t *fus, struct fus_name_t *name, struct fus_value_t *value_ptr){
    for(int i = a->values_end-1-1; i >= a->values_start; i -= 2){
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
    for(int i = a->values_end-1-1; i >= a->values_start; i -= 2){
        if(a->values[i].u.name == name){
            fus_value_attach(value);
            fus_value_detach(a->values[i+1], true);
            a->values[i+1] = value;
            return 0;
        }
    }
    return 2;
}

struct fus_value_t fus_obj_get_i(struct fus_arr_t *a, int i){
    int j = i*2 + 1;
    return fus_arr_get(a, j);
}

struct fus_value_t fus_obj_rip_i(struct fus_arr_t *a, struct fus_t *fus, int i){
    int j = i*2 + 1;
    struct fus_value_t value = fus_arr_get(a, j);
    fus_arr_set_weak(a, j, fus_value_name(fus->name_null));
    return value;
}

void fus_obj_set_i(struct fus_arr_t *a, int i, struct fus_value_t value){
    int j = i*2 + 1;
    fus_arr_set(a, j, value);
}

