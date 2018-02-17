#ifndef _FUS_H_
#define _FUS_H_

#define FUS_TYPE_INT      0
#define FUS_TYPE_NAME     1
#define FUS_TYPE_STRING   2
#define FUS_TYPE_ARRAY    3

#include "includes.h"
#include "value.h"
#include "arr.h"
#include "name.h"
#include "str.h"


struct fus_value_t;
struct fus_name_t;
struct fus_str_t;
struct fus_arr_t;
struct fus_t;


struct fus_t {
    size_t names_size;
    size_t n_names;
    struct fus_name_t **names;
    #define FUS_OP(NAME, TOKEN)     struct fus_name_t *name_##NAME;
    #define FUS_NAME(NAME)     FUS_OP(NAME, #NAME)
    #include "names.h"
    #undef FUS_NAME
    #undef FUS_OP
};

struct fus_name_t *fus_add_name(struct fus_t *fus, const char *data);

struct fus_t *fus_create(){
    struct fus_t *fus = calloc(1, sizeof(*fus));
    if(fus == NULL)return NULL;

    size_t names_size = 16;
    struct fus_name_t **names = calloc(names_size, sizeof(*names));
    if(names == NULL)return NULL;

    fus->names_size = names_size;
    fus->n_names = 0;
    fus->names = names;

    #define FUS_OP(NAME, TOKEN)     if((fus->name_##NAME = fus_add_name(fus, TOKEN)) == NULL)return NULL;
    #define FUS_NAME(NAME)     FUS_OP(NAME, #NAME)
    #include "names.h"
    #undef FUS_NAME
    #undef FUS_OP

    return fus;
}

void fus_show(struct fus_t *fus){
    printf("fus %p\n", fus);
    if(fus == NULL)return;
    printf("  names_size = %i\n", (int)fus->names_size);
    printf("  n_names = %i\n", (int)fus->n_names);
    printf("  names:\n");
    for(int i = 0; i < fus->n_names; i++){
        if(fus->names[i] == NULL){
            printf("    <NULL>\n");
        }else{
            printf("    %s\n", fus->names[i]->data);
        }
    }
}

int fus_expand_names(struct fus_t *fus){
    size_t names_size = fus->names_size;
    size_t new_names_size = names_size * 2;
    struct fus_name_t **new_names = realloc(fus->names, sizeof(*new_names) * new_names_size);
    if(new_names == NULL)return 1;

    memset(new_names + names_size, 0, names_size * sizeof(*new_names));

    fus->names_size = new_names_size;
    fus->names = new_names;
    return 0;
}

struct fus_name_t *fus_find_name(struct fus_t *fus, const char *data){
    for(int i = 0; i < fus->n_names; i++){
        struct fus_name_t *name = fus->names[i];
        if(strcmp(name->data, data) == 0){
            return name;
        }
    }
    return NULL;
}

struct fus_name_t *fus_add_name(struct fus_t *fus, const char *data){
    struct fus_name_t *name = fus_find_name(fus, data);
    if(name != NULL){
        return name;
    }

    name = fus_name_create(data);
    if(name == NULL)return NULL;

    if(fus->n_names == fus->names_size){
        RET_NULL_IF_NZ(fus_expand_names(fus));
    }
    fus->n_names++;
    fus->names[fus->n_names-1] = name;
    return name;
}

#endif