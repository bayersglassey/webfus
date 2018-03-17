
#include "fus.h"

void fus_value_show_simple(FILE *f, struct fus_value_t value){
    switch(value.type){
        case FUS_TYPE_INT: fprintf(f, "%i", value.u.i); break;
        case FUS_TYPE_SYM: fprintf(f, "`"); fus_name_show_simple(f, value.u.name); break;
        case FUS_TYPE_NAME: fus_name_show_simple(f, value.u.name); break;
        case FUS_TYPE_STR: fus_str_show_simple(f, value.u.s); break;
        case FUS_TYPE_ARR: fus_arr_show_simple(f, value.u.a); break;
        default: fprintf(f, "<UNKNOWN TYPE: %i>", value.type); break;
    }
}

void fus_value_show_recurse(FILE *f, struct fus_value_t value, int depth){
    if(value.type == FUS_TYPE_ARR){
        fus_arr_show_recurse(f, value.u.a, depth);
    }else{
        fus_value_show_simple(f, value);
    }
}

void fus_value_attach(struct fus_value_t value){
    switch(value.type){
        case FUS_TYPE_STR: fus_str_attach(value.u.s); break;
        case FUS_TYPE_ARR: fus_arr_attach(value.u.a); break;
        default: break;
    }
}

void fus_value_detach(struct fus_value_t value, bool free_when_refcount_zero){
    switch(value.type){
        case FUS_TYPE_STR: fus_str_detach(value.u.s, free_when_refcount_zero); break;
        case FUS_TYPE_ARR: fus_arr_detach(value.u.a, free_when_refcount_zero); break;
        default: break;
    }
}

struct fus_value_t fus_value_int(int i){
    struct fus_value_t value;
    value.type = FUS_TYPE_INT;
    value.u.i = i;
    return value;
}

struct fus_value_t fus_value_sym(struct fus_name_t *name){
    struct fus_value_t value;
    value.type = FUS_TYPE_SYM;
    value.u.name = name;
    return value;
}

struct fus_value_t fus_value_name(struct fus_name_t *name){
    struct fus_value_t value;
    value.type = FUS_TYPE_NAME;
    value.u.name = name;
    return value;
}

struct fus_value_t fus_value_bool(struct fus_t *fus, bool b){
    return fus_value_name(b? fus->name_true: fus->name_false);
}

struct fus_value_t fus_value_arr(struct fus_arr_t *a){
    struct fus_value_t value;
    value.type = FUS_TYPE_ARR;
    value.u.a = a;
    fus_arr_attach(a);
    return value;
}

struct fus_value_t fus_value_str(struct fus_str_t *s){
    struct fus_value_t value;
    value.type = FUS_TYPE_STR;
    value.u.s = s;
    fus_str_attach(s);
    return value;
}


bool fus_value_is_int(struct fus_t *fus, struct fus_value_t value){
    return value.type == FUS_TYPE_INT;
}
bool fus_value_is_sym(struct fus_t *fus, struct fus_value_t value){
    return value.type == FUS_TYPE_SYM;
}
bool fus_value_is_bool(struct fus_t *fus, struct fus_value_t value){
    return value.type == FUS_TYPE_NAME && (value.u.name == fus->name_true || value.u.name == fus->name_false);
}
bool fus_value_is_true(struct fus_t *fus, struct fus_value_t value){
    return value.type == FUS_TYPE_NAME && value.u.name == fus->name_true;
}
bool fus_value_is_str(struct fus_t *fus, struct fus_value_t value){
    return value.type == FUS_TYPE_STR;
}
bool fus_value_is_tagged(struct fus_t *fus, struct fus_value_t value, struct fus_name_t *tag){
    return value.type == FUS_TYPE_ARR && value.u.a != NULL && value.u.a->tag == tag;
}
bool fus_value_is_arr(struct fus_t *fus, struct fus_value_t value){
    return fus_value_is_tagged(fus, value, fus->name_arr);
}
bool fus_value_is_obj(struct fus_t *fus, struct fus_value_t value){
    return fus_value_is_tagged(fus, value, fus->name_obj);
}
bool fus_value_is_fun(struct fus_t *fus, struct fus_value_t value){
    return fus_value_is_tagged(fus, value, fus->name_fun);
}
bool fus_value_is_proc(struct fus_t *fus, struct fus_value_t value){
    return fus_value_is_tagged(fus, value, fus->name_proc);
}
bool fus_value_is_iter(struct fus_t *fus, struct fus_value_t value){
    return fus_value_is_tagged(fus, value, fus->name_iter);
}

bool fus_value_eq(struct fus_value_t value_x, struct fus_value_t value_y){
    if(value_x.type != value_y.type)return false;
    else if(value_x.type == FUS_TYPE_SYM || value_x.type == FUS_TYPE_NAME){
        return value_x.u.name == value_y.u.name;
    }else if(value_x.type == FUS_TYPE_INT){
        return value_x.u.i == value_y.u.i;
    }else if(value_x.type == FUS_TYPE_STR){
        /* check for NULLs */
        if(value_x.u.s == NULL)return value_y.u.s == NULL;
        if(value_y.u.s == NULL)return false;
        if(value_x.u.s->data == NULL)return value_y.u.s->data == NULL;
        if(value_y.u.s->data == NULL)return false;

        return strcmp(value_x.u.s->data, value_y.u.s->data) == 0;
    }else if(value_x.type == FUS_TYPE_ARR){
        int len = fus_arr_len(value_x.u.a);
        if(fus_arr_len(value_y.u.a) != len)return false;

        /* check for NULLs */
        if(value_x.u.a == NULL)return value_y.u.a == NULL;
        if(value_y.u.a == NULL)return false;

        if(value_x.u.a->tag != value_y.u.a->tag)return false;

        for(int i = 0; i < len; i++){
            if(!fus_value_eq(fus_arr_get(value_x.u.a, i), fus_arr_get(value_y.u.a, i)))return false;
        }
        return true;
    }else{
        ERR_INFO();
        fprintf(stderr, "Unrecognized type: %i\n", value_x.type);
        return false; // ??
    }
}
