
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

    fus->modules = fus_arr_create(fus->name_arr, 0);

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



/*********
 * NAMES *
 *********/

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



/***********
 * MODULES *
 ***********/

int fus_add_module_entry(struct fus_t *fus, struct fus_name_t *tag, struct fus_value_t name, struct fus_arr_t *data){
    struct fus_arr_t *entry = fus_arr_create(fus->name_arr, 3);
    RET_1_IF_NULL(entry);

    if(data == NULL){
        data = fus_arr_create(fus->name_arr, 0);
        RET_1_IF_NULL(data);
    }

    fus_arr_set(entry, 0, fus_value_sym(tag));
    fus_arr_set(entry, 1, name);
    fus_arr_set(entry, 2, fus_value_arr(data));

    RET_IF_NZ(fus_arr_push(fus->modules, fus_value_arr(entry)));
    return 0;
}

int fus_module_find_entry(struct fus_t *fus, struct fus_arr_t *module_entries, struct fus_value_t value_name){
    int n_entries = fus_arr_len(module_entries);
    for(int i = 0; i < n_entries; i++){
        int entry_i = fus_arr_get(module_entries, i).u.i;
        struct fus_arr_t *entry = fus_arr_get(fus->modules, entry_i).u.a;
        struct fus_value_t value_entry_name = fus_arr_get(entry, 1);
        bool names_eq = fus_value_eq(value_name, value_entry_name);
        if(names_eq)return i;
    }
    return -1;
}

int fus_parse_def(struct fus_t *fus, int cur_module_i, struct fus_value_t value_name, struct fus_value_t value_code){
    /* turn cur_module_i index into pointers to module data */
    struct fus_arr_t *cur_module = fus_arr_get(fus->modules, cur_module_i).u.a;
    struct fus_arr_t *cur_module_entries = fus_arr_get(cur_module, 2).u.a;

    /* Check that name is unique in current module */
    int entry_i = fus_module_find_entry(fus, cur_module_entries, value_name);
    if(entry_i != -1){
        ERR_INFO();
        fprintf(stderr, "Attempted to redefine: ");
        fus_value_show_simple(stderr, value_name);
        fprintf(stderr, "\n");
        return 2;
    }

    /* Add an entry for the def */
    RET_IF_NZ(fus_add_module_entry(fus, fus->name_def, value_name, value_code.u.a));

    /* Add entry's index to current module */
    int def_i = fus_arr_len(fus->modules) - 1;
    RET_IF_NZ(fus_arr_push(cur_module_entries, fus_value_int(def_i)));

    /* Report success */
    printf("Defined: ");
    fus_value_show_simple(stdout, value_name);
    printf("\n");
    return 0;
}

int fus_parse_module(
    struct fus_t *fus,
    int *cur_module_i_ptr, struct fus_arr_t **code_ptr, int *code_i_ptr,
    struct fus_arr_t *module_stack, struct fus_value_t value_name, struct fus_value_t value_code
){
    int cur_module_i = *cur_module_i_ptr;
    struct fus_arr_t *code = *code_ptr;
    int code_i = *code_i_ptr;

    /* turn cur_module_i index into pointers to module data */
    struct fus_arr_t *cur_module = fus_arr_get(fus->modules, cur_module_i).u.a;
    struct fus_arr_t *cur_module_entries = fus_arr_get(cur_module, 2).u.a;

    /* Push old module and its code onto stack */
    RET_IF_NZ(fus_arr_push(module_stack, fus_value_int(cur_module_i)));
    RET_IF_NZ(fus_arr_push(module_stack, fus_value_arr(code)));
    RET_IF_NZ(fus_arr_push(module_stack, fus_value_int(code_i)));

    /* Add an entry for the new module */
    RET_IF_NZ(fus_add_module_entry(fus, fus->name_module, value_name, NULL));

    /* Add entry's index to current module */
    int def_i = fus_arr_len(fus->modules) - 1;
    RET_IF_NZ(fus_arr_push(cur_module_entries, fus_value_int(def_i)));

    /* Set new module as the current one */
    *cur_module_i_ptr = fus_arr_len(fus->modules) - 1;
    *code_ptr = value_code.u.a;
    *code_i_ptr = 0;

    /* Alert the media! */
    printf("Loading module: ");
    fus_value_show_simple(stdout, value_name);
    printf("\n");
    return 0;
}

int fus_load_modules(struct fus_t *fus, struct fus_arr_t *code, const char *filename){
    /*
        Parses webfus code like this:

            module Geom:
                module Vec:
                    def vec: mkarr 0, 0, 0, 0, return
                import Vec: vec

        ...generating a table like this:

            :
                : module "<filename>": 1
                : module Geom: 2 4
                : module Vec: 3
                : def vec: mkarr 0, 0, 0, 0, return
                : ref vec 3

        The table can be called "modules". E.g. fus->modules.
        We need functions parse_module, parse_import, parse_def.
        They take a "code" arr and the "modules" table, and add
        more stuff to the table.

        Current module: index, maybe pointer to its list of refs.
            When a new thing is added to table, new thing's index
            is also added to current module's list of refs.
            Current module starts out at THIS_FILE.
        Stack: triplets (module_index, code, code_i)

        parse_module: adds new module, pushes old cur_module
            to stack, sets cur_module to the new one.
        parse_def: just adds the def entry, with code as-is.
            Once we have the full module structure, we can compile
            + evaluate all defs.
        parse_import:
            Initial search module is found by resolving name in the usual way.
            Subsequent names are resolved by only searching current search
            module.
            There is a stack of (search_module_index, code, code_i).
            We traverse the code. For each name:
                - We look up the name in current search module.
                    Whatever we find is called the "target".

                - If an arr follows, we push to stack, replace code with the
                arr, replace search module with the target (which should be
                a module).
                - Otherwise, we add to current module a ref to target.
                    If "=&x" follows, we change the ref's name to x.


        REQUIRE VS IMPORT:
        Imports within the file are clear enough: their code is right there.
        It's stuff coming from outside the file which are difficult: where
        do they come from, how do we specify them, etc.
        Yet, once they're found, it seems like they should behave the same
        as a module defined in the same file.
        So, let's add a "require" action.
        Simplest use is "require: math" or whatever.
        More complicated use would be "require: math==1.0", etc.
        So different files can require different versions of same library.

            require: math
            import: math: floor ceil
            module Geom:
                module Vec:
                    def vec: mkarr 0, 0, 0, 0, return
                module Trf:
                    import: Vec: vec

        ...so we don't need to worry about inter-file stuff right away.
        Just get modules working.

    */

    /* Create a new module entry for the file whose modules we're about to load */
    struct fus_str_t *str_filename = fus_str_create_dup(filename);
    RET_1_IF_NULL(str_filename);
    RET_IF_NZ(fus_add_module_entry(fus, fus->name_module, fus_value_str(str_filename), NULL));
    int cur_module_i = fus_arr_len(fus->modules) - 1;

    /* Set up variables for recursively traversing the file's code etc */
    int code_i = 0;
    struct fus_arr_t *module_stack = fus_arr_create(fus->name_arr, 0);
    RET_1_IF_NULL(module_stack);

    while(1){
        /* Handle end of code */
        while(code_i >= fus_arr_len(code) && fus_arr_len(module_stack) > 0){
            /* pop from stack, continue loading modules from that code */
            int stack_last = fus_arr_len(module_stack) - 1;
            cur_module_i = fus_arr_get(module_stack, stack_last - 2).u.i;
            code = fus_arr_get(module_stack, stack_last - 1).u.a;
            code_i = fus_arr_get(module_stack, stack_last - 0).u.i;
            fus_arr_drop_n(module_stack, 3);
        }
        if(code_i >= fus_arr_len(code)){
            /* empty stack -- done loading modules! */
            break;
        }

        /* Parse: def/module/import <sym> <arr> */
        ASSERT_CODE_LEN(code_i + 2, fus_arr_len(code))
        struct fus_value_t value_action = fus_arr_get(code, code_i);
        ASSERT_TYPE(value_action, FUS_TYPE_SYM, "sym")
        struct fus_value_t value_name = fus_arr_get(code, code_i + 1);
        ASSERT_TYPE(value_name, FUS_TYPE_SYM, "sym")
        struct fus_value_t value_code = fus_arr_get(code, code_i + 2);
        ASSERT_TYPE(value_code, FUS_TYPE_ARR, "arr")
        code_i += 3;

        if(value_action.u.name == fus->name_def){
            RET_IF_NZ(fus_parse_def(fus, cur_module_i, value_name, value_code));
        }else if(value_action.u.name == fus->name_module){
            RET_IF_NZ(fus_parse_module(fus, &cur_module_i, &code, &code_i, module_stack, value_name, value_code));
        }else if(value_action.u.name == fus->name_import){
            /* Alert the media! */
            printf("Importing from module: ");
            fus_value_show_simple(stdout, value_name);
            printf("\n");
        }else{
            ERR_INFO(); fprintf(stderr, "While loading modules, encountered unexpected sym: ");
            fus_value_show_simple(stderr, value_action);
            fprintf(stderr, "\n"); return 2;
        }
    }
    printf("Loaded modules: ");
    fus_arr_show_recurse(stdout, fus->modules, 0);
    printf("\n");
    return 0;
}

