
#include "fus.h"


#define FUS_MODULE_FIELD_PARENT_I  0
#define FUS_MODULE_FIELD_TAG       1
#define FUS_MODULE_FIELD_NAME      2
#define FUS_MODULE_FIELD_DATA      3
#define FUS_MODULE_FIELDS          4

#define ASSERT_CODE_LEN(_i, _len, _n) { \
    int i = (_i); \
    int len = (_len); \
    int n = (_n); \
    if(i + n > len){ \
        ERR_INFO(); \
        fprintf(stderr, "Expected %i values, only got %i: ", n, len - i); \
        fus_arr_show_recurse(stderr, code, 0); \
        fprintf(stderr, "\n"); \
        return 2; \
    } \
}

#define ASSERT_TYPE(value, EXPECTED_TYPE, expected_type) \
    if((value).type != EXPECTED_TYPE){ \
        ERR_INFO(); fprintf(stderr, "Expected %s, but got: ", expected_type); \
        fus_value_show_recurse(stderr, (value), 0); \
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

int fus_module_find_entry(struct fus_t *fus, struct fus_arr_t *module_entries, struct fus_value_t value_name){
    /* Finds entry with given name in given module */
    int n_entries = fus_arr_len(module_entries);
    for(int i = 0; i < n_entries; i++){
        int entry_i = fus_arr_get(module_entries, i).u.i;
        struct fus_arr_t *entry = fus_arr_get(fus->modules, entry_i).u.a;
        struct fus_value_t value_entry_name = fus_arr_get(entry, FUS_MODULE_FIELD_NAME);
        bool names_eq = fus_value_eq(value_name, value_entry_name);
        if(names_eq)return entry_i;
    }
    return -1;
}

int fus_modules_find_entry(struct fus_t *fus, int module_i, struct fus_value_t value_name){
    /* Finds entry by resolving given name, looking first in current module, then parent, etc */
    while(module_i != -1){
        /* turn module_i index into pointers to module data */
        struct fus_arr_t *module = fus_arr_get(fus->modules, module_i).u.a;
        struct fus_arr_t *module_entries = fus_arr_get(module, FUS_MODULE_FIELD_DATA).u.a;

        /* look for entry in current module */
        int entry_i = fus_module_find_entry(fus, module_entries, value_name);
        if(entry_i != -1)return entry_i;

        /* if not found, jump up to parent and continue search */
        module_i = fus_arr_get(module, FUS_MODULE_FIELD_PARENT_I).u.i;
    }
    return -1;
}

int fus_add_module_entry(struct fus_t *fus, int parent_i, struct fus_name_t *tag, struct fus_value_t value_name, struct fus_value_t value_data){
    struct fus_arr_t *parent = NULL;
    struct fus_arr_t *parent_entries = NULL;

    if(parent_i != -1){
        /* Get parent module & its entries */
        parent = fus_arr_get(fus->modules, parent_i).u.a;
        parent_entries = fus_arr_get(parent, FUS_MODULE_FIELD_DATA).u.a;

        /* Check that name is unique in parent module */
        int entry_i = fus_module_find_entry(fus, parent_entries, value_name);
        if(entry_i != -1){
            ERR_INFO();
            fprintf(stderr, "Attempted to redefine: ");
            fus_value_show_simple(stderr, value_name);
            fprintf(stderr, "\n");
            return 2;
        }
    }

    /* create new entry */
    struct fus_arr_t *entry = fus_arr_create(fus->name_arr, FUS_MODULE_FIELDS);
    RET_1_IF_NULL(entry);
    fus_arr_set(entry, 0, fus_value_int(parent_i));
    fus_arr_set(entry, 1, fus_value_sym(tag));
    fus_arr_set(entry, 2, value_name);
    fus_arr_set(entry, 3, value_data);

    /* Add entry to fus->modules */
    RET_IF_NZ(fus_arr_push(fus->modules, fus_value_arr(entry)));

    /* Add entry's index to parent's arr of entries */
    if(parent_i != -1){
        int entry_i = fus_arr_len(fus->modules) - 1;
        RET_IF_NZ(fus_arr_push(parent_entries, fus_value_int(entry_i)));
    }

    return 0;
}

int fus_add_module_entry_def(struct fus_t *fus, int parent_i, struct fus_value_t value_name, struct fus_arr_t *code){
    return fus_add_module_entry(fus, parent_i, fus->name_def, value_name, fus_value_arr(code));
}

int fus_add_module_entry_struct(struct fus_t *fus, int parent_i, struct fus_value_t value_name, struct fus_arr_t *code){
    return fus_add_module_entry(fus, parent_i, fus->name_struct, value_name, fus_value_arr(code));
}

int fus_add_module_entry_module(struct fus_t *fus, int parent_i, struct fus_value_t value_name){
    struct fus_arr_t *entries = fus_arr_create(fus->name_arr, 0);
    RET_1_IF_NULL(entries);
    return fus_add_module_entry(fus, parent_i, fus->name_module, value_name, fus_value_arr(entries));
}

int fus_add_module_entry_ref(struct fus_t *fus, int parent_i, struct fus_value_t value_name, int ref_i){
    return fus_add_module_entry(fus, parent_i, fus->name_ref, value_name, fus_value_int(ref_i));
}

int fus_parse_def(struct fus_t *fus, int cur_module_i, struct fus_value_t value_name, struct fus_value_t value_code){
    /* Add an entry for the def */
    RET_IF_NZ(fus_add_module_entry_def(fus, cur_module_i, value_name, value_code.u.a));

    /* Report success */
    printf("Defined: %i: ", fus_arr_len(fus->modules) - 1);
    fus_value_show_simple(stdout, value_name);
    printf("\n");
    return 0;
}

int fus_parse_struct(struct fus_t *fus, int cur_module_i, struct fus_value_t value_name, struct fus_value_t value_code){
    /* Add an entry for the struct */
    RET_IF_NZ(fus_add_module_entry_struct(fus, cur_module_i, value_name, value_code.u.a));

    /* Report success */
    printf("Defined struct: %i: ", fus_arr_len(fus->modules) - 1);
    fus_value_show_simple(stdout, value_name);
    printf("\n");
    return 0;
}

int fus_parse_module(
    struct fus_t *fus,
    int *cur_module_i_ptr, struct fus_arr_t **code_ptr, int *code_i_ptr,
    struct fus_arr_t *module_stack, struct fus_value_t value_name, struct fus_value_t value_code
){
    /* Dereference "by reference" argument pointers */
    int cur_module_i = *cur_module_i_ptr;
    struct fus_arr_t *code = *code_ptr;
    int code_i = *code_i_ptr;

    /* Add an entry for the new module */
    RET_IF_NZ(fus_add_module_entry_module(fus, cur_module_i, value_name));

    /* Push old module and its code onto stack */
    RET_IF_NZ(fus_arr_push(module_stack, fus_value_int(cur_module_i)));
    RET_IF_NZ(fus_arr_push(module_stack, fus_value_arr(code)));
    RET_IF_NZ(fus_arr_push(module_stack, fus_value_int(code_i)));

    /* Set new module as the current one */
    *cur_module_i_ptr = fus_arr_len(fus->modules) - 1;
    *code_ptr = value_code.u.a;
    *code_i_ptr = 0;

    /* Alert the media! */
    printf("Loading module: %i: ", *cur_module_i_ptr);
    fus_value_show_simple(stdout, value_name);
    printf("\n");
    return 0;
}

int fus_parse_import_assert_module(struct fus_t *fus, int import_module_i, struct fus_value_t value_name){
    /* Make sure we're importing from a module */
    struct fus_arr_t *import_module = fus_arr_get(fus->modules, import_module_i).u.a;
    struct fus_name_t *import_module_tag = fus_arr_get(import_module, FUS_MODULE_FIELD_TAG).u.name;
    if(import_module_tag != fus->name_module){
        ERR_INFO();
        fprintf(stderr, "Tried to import from something other than a module: %i: ", import_module_i);
        fus_value_show_simple(stderr, value_name);
        fprintf(stderr, " ...is a: ");
        fus_name_show_simple(stderr, import_module_tag);
        fprintf(stderr, "\n");
        return 2;
    }
    return 0;
}

int fus_modules_resolve_refs(struct fus_t *fus, int entry_i){
    while(1){
        struct fus_arr_t *entry = fus_arr_get(fus->modules, entry_i).u.a;
        struct fus_name_t *entry_tag = fus_arr_get(entry, FUS_MODULE_FIELD_TAG).u.name;
        if(entry_tag != fus->name_ref)break;
        entry_i = fus_arr_get(entry, FUS_MODULE_FIELD_DATA).u.i;
    }
    return entry_i;
}

int fus_parse_import(struct fus_t *fus, int cur_module_i, struct fus_value_t value_name, struct fus_value_t value_code){
    /*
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

    TODO: fus_name_t should have a boolean stating whether it's a name or
    an op. E.g. "x" versus "+". And then we need to check for that, e.g.
    not allow ops as the names of modules, imports, etc.
    */

    /* Set up variables for recursively traversing the import syntax */
    struct fus_arr_t *code = value_code.u.a;
    int code_i = 0;
    struct fus_arr_t *import_stack = fus_arr_create(fus->name_arr, 0);
    RET_1_IF_NULL(import_stack);

    /* Find initial module */
    int import_module_i = fus_modules_find_entry(fus, cur_module_i, value_name);
    if(import_module_i == -1){
        ERR_INFO();
        fprintf(stderr, "Couldn't find initial module: ");
        fus_value_show_simple(stderr, value_name);
        fprintf(stderr, "\n");
        return 2;
    }

    /* Follow references until we get (hopefully) a module */
    import_module_i = fus_modules_resolve_refs(fus, import_module_i);

    /* Make sure the entry we found is a module */
    RET_IF_NZ(fus_parse_import_assert_module(fus, import_module_i, value_name));

    while(1){
        /* Handle end of code */
        while(code_i >= fus_arr_len(code) && fus_arr_len(import_stack) > 0){
            printf("+ Leaving import module: %i\n", import_module_i);
            /* pop from stack, continue importing */
            int stack_last = fus_arr_len(import_stack) - 1;
            import_module_i = fus_arr_get(import_stack, stack_last - 2).u.i;
            code = fus_arr_get(import_stack, stack_last - 1).u.a;
            code_i = fus_arr_get(import_stack, stack_last - 0).u.i;
            fus_arr_drop_n(import_stack, 3, false);
        }
        if(code_i >= fus_arr_len(code)){
            printf("+ Done import!\n");
            /* empty stack -- done import! */
            break;
        }

        int code_len = fus_arr_len(code);

        /* turn import_module_i index into pointers to module data */
        struct fus_arr_t *import_module = fus_arr_get(fus->modules, import_module_i).u.a;
        struct fus_arr_t *import_module_entries = fus_arr_get(import_module, FUS_MODULE_FIELD_DATA).u.a;

        fprintf(stdout, "+ Current import module: %i: ", import_module_i);
        fus_value_show_simple(stdout, fus_arr_get(import_module, FUS_MODULE_FIELD_NAME));
        fprintf(stdout, "\n");

        /* get name */
        ASSERT_CODE_LEN(code_i, code_len, 1)
        value_name = fus_arr_get(code, code_i);
        ASSERT_TYPE(value_name, FUS_TYPE_SYM, "sym")
        code_i++;

        fprintf(stdout, "+ Looking up: ");
        fus_value_show_simple(stdout, value_name);
        fprintf(stdout, "\n");

        /* look up name */
        int entry_i = fus_module_find_entry(fus, import_module_entries, value_name);
        if(entry_i == -1){
            ERR_INFO();
            fprintf(stderr, "Couldn't find: ");
            fus_value_show_simple(stderr, value_name);
            fprintf(stderr, " ...in: ");
            fus_arr_show_recurse(stderr, import_module_entries, 0);
            fprintf(stderr, "\n");
            return 2;
        }

        /* parse extra syntax */
        bool rename_ref = false;
        if(code_i < code_len){
            struct fus_value_t value_next = fus_arr_get(code, code_i);
            if(value_next.type == FUS_TYPE_ARR){
                code_i++;

                /* Follow references until we get (hopefully) a module */
                entry_i = fus_modules_resolve_refs(fus, entry_i);

                /* Make sure the entry we found is a module */
                RET_IF_NZ(fus_parse_import_assert_module(fus, entry_i, value_name));

                /* Push old module and its code onto stack */
                RET_IF_NZ(fus_arr_push(import_stack, fus_value_int(import_module_i)));
                RET_IF_NZ(fus_arr_push(import_stack, fus_value_arr(code)));
                RET_IF_NZ(fus_arr_push(import_stack, fus_value_int(code_i)));

                /* Set new current module */
                import_module_i = entry_i;
                code = value_next.u.a;
                code_i = 0;

                /* Skip creation of a ref, just keep parsing the module we just entered */
                continue;
            }else if(value_next.type == FUS_TYPE_SYM){
                /* This reference uses an alias */
                const char *name = value_next.u.name->data;
                if(strcmp(name, "=&") == 0){
                    code_i++;
                    rename_ref = true;
                }
            }
        }

        /* figure out ref's name */
        struct fus_value_t value_refname = value_name;
        if(rename_ref){
            /* get alias name */
            ASSERT_CODE_LEN(code_i, code_len, 1)
            value_refname = fus_arr_get(code, code_i);
            ASSERT_TYPE(value_name, FUS_TYPE_SYM, "sym")
            code_i++;
        }

        /* Create a new module entry for the ref */
        RET_IF_NZ(fus_add_module_entry_ref(fus, cur_module_i, value_refname, entry_i));

        /* Report success! */
        printf("Imported: %i: ", fus_arr_len(fus->modules) - 1);
        fus_value_show_simple(stdout, value_name);
        printf(" ...as: ");
        fus_value_show_simple(stdout, value_refname);
        printf(" ...pointing to: %i\n", entry_i);
    }
    return 0;
}

int fus_load_modules(struct fus_t *fus, struct fus_arr_t *code, const char *filename){
    /*
        Parses webfus code like this:

            module Geom:
                module Vec:
                    def vec: mkarr 0, 0, 0, 0, return
                import Vec: vec

        ...generating an arr in fus->modules like this:

            :
                : -1 module "<filename>": 1
                :  0 module Geom: 2 4
                :  1 module Vec: 3
                :  2 def vec: mkarr 0, 0, 0, 0, return
                :  1 ref vec 3

        ...where each entry has the form:

            : parent_index module|def|ref name entries

        -----------------------------

        This has all been very interesting, but really I would rather not
        write this kind of thing in C.
        It's much better than "raw" C (without fus_value_t and friends), but
        still not great.
        So what would be more easily implementable in C?
        Flat nametables.
        That's really the point, eh -- C sucks for nested things.
        So, the almost-bytecode would only allow this kind of thing:

            def add: +
            def p3: p p p
            def test: 1 2 @add p

        I'm not sure what becomes of our whole "funlike" apparatus.
        How about variables?.. is a new scope actually created with each
        "@f"-style call?

        It seems like we're pushing for something more like a pure Forth.
        We can even leave "scope" etc in this language:

            def f: scope:
                arg ='x arg ='y
                'x 'y + return

            def test: @f 1 apply 2 apply 3 == assert

    I think my question is basically: can we e.g. reimplement our "modules"
    C code in this language?
    And is it nicer than C?
    And can we then use it to implement a different language, still using
    our s-expressions, with the Forthy language as a compilation target?

    So, TODO: write an implementation of this file's modules in Forthy
    webfus.

    */


    FUS_ARR_DEBUG_ATTACH = true;

    /* Create a new module entry for the file whose modules we're about to load */
    struct fus_str_t *str_filename = fus_str_create_dup(filename);
    RET_1_IF_NULL(str_filename);
    RET_IF_NZ(fus_add_module_entry_module(fus, -1, fus_value_str(str_filename)));
    int cur_module_i = fus_arr_len(fus->modules) - 1;

    /* Set up variables for recursively traversing the file's code etc */
    int code_i = 0;
    struct fus_arr_t *module_stack = fus_arr_create(fus->name_arr, 0);
    RET_1_IF_NULL(module_stack);

    while(1){
        /* Handle end of code */
        while(code_i >= fus_arr_len(code) && fus_arr_len(module_stack) > 0){
            printf("Loaded module: %i\n", cur_module_i);
            printf("POP\n");
            /* pop from stack, continue loading modules from that code */
            int stack_last = fus_arr_len(module_stack) - 1;
            printf("  stack_last: %i\n", stack_last);
            cur_module_i = fus_arr_get(module_stack, stack_last - 2).u.i;
            code = fus_arr_get(module_stack, stack_last - 1).u.a;
            code_i = fus_arr_get(module_stack, stack_last - 0).u.i;
            fus_arr_drop_n(module_stack, 3, false);
            printf("  cur_module_i: %i\n", cur_module_i);
            printf("  code_i: %i\n", code_i);
            printf("  code: ");
            //fus_arr_show_recurse(stdout, code, 0);
            fus_arr_show_simple(stdout, code);
            printf("\n");
        }
        if(code_i >= fus_arr_len(code)){
            printf("BREAK\n");
            /* empty stack -- done loading modules! */
            break;
        }

        /* Parse: def/module/import <sym> <arr> */
        ASSERT_CODE_LEN(code_i, fus_arr_len(code), 3)
        struct fus_value_t value_action = fus_arr_get(code, code_i);
        ASSERT_TYPE(value_action, FUS_TYPE_SYM, "sym")
        struct fus_value_t value_name = fus_arr_get(code, code_i + 1);
        ASSERT_TYPE(value_name, FUS_TYPE_SYM, "sym")
        struct fus_value_t value_code = fus_arr_get(code, code_i + 2);
        ASSERT_TYPE(value_code, FUS_TYPE_ARR, "arr")
        code_i += 3;

        if(value_action.u.name == fus->name_def){
            RET_IF_NZ(fus_parse_def(fus, cur_module_i, value_name, value_code));
        }else if(value_action.u.name == fus->name_struct){
            RET_IF_NZ(fus_parse_struct(fus, cur_module_i, value_name, value_code));
        }else if(value_action.u.name == fus->name_module){
            RET_IF_NZ(fus_parse_module(fus, &cur_module_i, &code, &code_i, module_stack, value_name, value_code));
        }else if(value_action.u.name == fus->name_import){
            RET_IF_NZ(fus_parse_import(fus, cur_module_i, value_name, value_code));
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

