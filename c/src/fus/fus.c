
#include "fus.h"


#define ASSERT_CODE_LEN(i, n) \
    if((i) >= (n)){ \
        ERR_INFO(); \
        fprintf(stderr, "Hit end of code.\n"); \
        return 2; \
    }

#define ASSERT_TYPE(value, EXPECTED_TYPE, expected_type) \
    if((value).type != EXPECTED_TYPE){ \
        ERR_INFO(); fprintf(stderr, "Expected %s, but got: ", expected_type); \
        fus_value_show_simple(stderr, (value)); \
        fprintf(stderr, "\n"); return 2; \
    }


struct fus_t *fus_create(){
    struct fus_t *fus = calloc(1, sizeof(*fus));
    if(fus == NULL)return NULL;

    int names_size = 16;
    struct fus_name_t **names = calloc(names_size, sizeof(*names));
    if(names == NULL)return NULL;

    fus->names_size = names_size;
    fus->n_names = 0;
    fus->names = names;

    #define FUS_OP_NOCLOBBER(NAME, TOKEN)     if((fus->NAME = fus_add_name(fus, TOKEN, strlen(TOKEN), &fus_##NAME##_action)) == NULL)return NULL;
    #define FUS_OP(NAME, TOKEN) FUS_OP_NOCLOBBER(name_##NAME, TOKEN)
    #define FUS_NAME(NAME) FUS_OP(NAME, #NAME)
    #include "names.h"
    #undef FUS_NAME
    #undef FUS_OP
    #undef FUS_OP_NOCLOBBER

    fus->modules = fus_obj_create(fus, NULL);

    return fus;
}

void fus_show(FILE *f, struct fus_t *fus){
    fprintf(f, "fus %p\n", fus);
    if(fus == NULL)return;
    fprintf(f, "  names_size = %i\n", fus->names_size);
    fprintf(f, "  n_names = %i\n", fus->n_names);
    fprintf(f, "  names:\n");
    for(int i = 0; i < fus->n_names; i++){
        if(fus->names[i] == NULL){
            fprintf(f, "    <NULL>\n");
        }else{
            fprintf(f, "    %s\n", fus->names[i]->data);
        }
    }
    fprintf(f, "  modules: ");
    fus_arr_show_simple(f, fus->modules);
    fprintf(f, "\n");
}

int fus_expand_names(struct fus_t *fus){
    int names_size = fus->names_size;
    int new_names_size = names_size * 2;
    struct fus_name_t **new_names = realloc(fus->names, sizeof(*new_names) * new_names_size);
    if(new_names == NULL)return 1;

    memset(new_names + names_size, 0, names_size * sizeof(*new_names));

    fus->names_size = new_names_size;
    fus->names = new_names;
    return 0;
}

struct fus_name_t *fus_find_name(struct fus_t *fus, const char *data, int data_len){
    for(int i = 0; i < fus->n_names; i++){
        struct fus_name_t *name = fus->names[i];
        if(strlen(name->data) == data_len && strncmp(name->data, data, data_len) == 0){
            return name;
        }
    }
    return NULL;
}

struct fus_name_t *fus_add_name(struct fus_t *fus, const char *data, int data_len, fus_name_action *action){
    struct fus_name_t *name = fus_find_name(fus, data, data_len);
    if(name != NULL){
        return name;
    }

    name = fus_name_create(data, data_len, action);
    if(name == NULL)return NULL;

    if(fus->n_names == fus->names_size){
        RET_NULL_IF_NZ(fus_expand_names(fus));
    }
    fus->n_names++;
    fus->names[fus->n_names-1] = name;
    return name;
}

int fus_load_modules(struct fus_t *fus, struct fus_arr_t *code){
    int code_i = 0;
    int code_len = fus_arr_len(code);
    while(code_i < code_len){
        struct fus_value_t value_action = fus_arr_get(code, code_i);
        ASSERT_TYPE(value_action, FUS_TYPE_NAME, "name")

        if(value_action.u.name == fus->name_def){
            ASSERT_CODE_LEN(code_i + 2, code_len)

            struct fus_value_t value_name = fus_arr_get(code, code_i + 1);
            ASSERT_TYPE(value_name, FUS_TYPE_NAME, "name")

            struct fus_value_t value_data = fus_arr_get(code, code_i + 2);
            ASSERT_TYPE(value_data, FUS_TYPE_ARR, "arr")

            RET_IF_NZ(fus_def(fus, value_name.u.name, value_data.u.a));

            printf("Defined: ");
            fus_value_show_simple(stdout, value_name);
            printf("\n");
            code_i += 3;
        }else if(value_action.u.name == fus->name_module){
            ASSERT_CODE_LEN(code_i + 2, code_len)

            struct fus_value_t value_name = fus_arr_get(code, code_i + 1);
            ASSERT_TYPE(value_name, FUS_TYPE_NAME, "name")

            struct fus_value_t value_data = fus_arr_get(code, code_i + 2);
            ASSERT_TYPE(value_data, FUS_TYPE_ARR, "arr")

            RET_IF_NZ(fus_load_module(fus, value_name.u.name, value_data.u.a));

            printf("Loaded module: ");
            fus_value_show_simple(stdout, value_name);
            printf("\n");
            code_i += 3;
        }else{
            ERR_INFO(); fprintf(stderr, "While loading modules, encountered unexpected name: ");
            fus_value_show_simple(stderr, value_action);
            fprintf(stderr, "\n"); return 2;
        }
    }
    printf("Loaded modules:\n");
    fus_arr_show_recurse(stdout, fus->modules, 1);
    printf("\n");
    return 0;
}

int fus_load_module(struct fus_t *fus, struct fus_name_t *name, struct fus_arr_t *code){
    return 0;
}

int fus_def(struct fus_t *fus, struct fus_name_t *name, struct fus_arr_t *code){
    bool found_name = fus_obj_get(fus->modules, name, NULL) == 0;
    if(found_name){
        ERR_INFO(); fprintf(stderr, "Attempted to redefine: ");
        fus_name_show_simple(stderr, name);
        fprintf(stderr, "\n"); return 2;
    }

    struct fus_state_t *state = fus_state_create(fus);
    if(state == NULL)return 1;
    RET_IF_NZ(fus_state_load_code(state, code));
    RET_IF_NZ(fus_state_run(state));

    struct fus_value_t value = fus_arr_get_first(state->stack);
    fus_obj_add(fus->modules, name, value);

    return 0;
}

