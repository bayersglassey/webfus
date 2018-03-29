
#include "fus.h"

bool FUS_ARR_DEBUG_ATTACH = true;
bool FUS_ARR_DEBUG_DETACH = true;

bool FUS_ARR_DEBUG_CALLS = true;
bool FUS_ARR_SHOW_REFCOUNTS = true;

bool FUS_ARR_WARN_FREES = true;
bool FUS_ARR_SHOW_FREES = true;


struct fus_arr_t *fus_arr_create(struct fus_name_t *tag, int n_values){
    int values_size = INT_MAX(n_values, 4);
    struct fus_arr_t *a = calloc(1, sizeof(*a));
    if(a == NULL)return NULL;
    struct fus_value_t *values = calloc(values_size, sizeof(*values));
    if(values == NULL)return NULL;
    if(FUS_ARR_DEBUG_CALLS)printf("%s: %p\n", __func__, a);
    a->refcount = 0;
    a->tag = tag;
    a->values_size = values_size;
    a->values_start = 0;
    a->values_end = n_values;
    a->values = values;
    return a;
}

struct fus_arr_t *fus_arr_unique(struct fus_arr_t *a){
    /* Returns an array with the same elements as a, and a refcount of 1.
    That array might be a itself (if its refcount is already 1), or it might
    be a freshly allocated copy. */

    if(FUS_ARR_DEBUG_CALLS)printf("%s: %p\n", __func__, a);

    if(a == NULL)return NULL;
    if(a->refcount <= 1){
        if(a->refcount == 0){
            /* "promote" arrs with no refcount */
            a->refcount = 1;
        }else if(a->refcount < 0){
            /* This probably doesn't need to be an error, but negative refcounts
            really shouldn't be allowed, so we might as well catch them here */
            ERR_INFO();
            fprintf(stderr, "WARNING: arr with negative refcount (%i)\n", a->refcount);
            return NULL;
        }
        return a;
    }
    int n_values = fus_arr_len(a);
    struct fus_arr_t *new_a = fus_arr_create(a->tag, n_values);
    if(new_a == NULL)return NULL;
    fus_arr_attach(new_a);
    for(int i = 0; i < n_values; i++){
        fus_arr_set(new_a, i, fus_arr_get(a, i));
    }
    return new_a;
}

int fus_arr_mkunique(struct fus_arr_t **a_ptr){
    if(FUS_ARR_DEBUG_CALLS)printf("%s: %p\n", __func__, *a_ptr);
    struct fus_arr_t *new_a = fus_arr_unique(*a_ptr);
    if(new_a == NULL)return 1;
    *a_ptr = new_a;
    return 0;
}

struct fus_name_t *fus_arr_tag(struct fus_arr_t *a){
    if(a == NULL)return NULL;
    return a->tag;
}

int fus_arr_len(struct fus_arr_t *a){
    if(a == NULL)return 0;
    return a->values_end - a->values_start;
}

int fus_arr_assert_len(struct fus_arr_t *a, int min_len){
    if(fus_arr_len(a) < min_len){
        ERR_INFO();
        fprintf(stderr, "Length < %i: %i\n", min_len, fus_arr_len(a));
        return 2;
    }
    return 0;
}

int fus_arr_find(struct fus_arr_t *a, struct fus_value_t value){
    int a_len = fus_arr_len(a);
    for(int i = 0; i < a_len; i++){
        bool eq = fus_value_eq(fus_arr_get(a, i), value);
        if(eq)return i;
    }
    return -1;
}

void fus_arr_show_recurse(FILE *f, struct fus_arr_t *a, int depth){
    if(a == NULL)fprintf(f, "<NULL ARR>");
    else{
        fprintf(f, "(");
        fus_name_show_simple(f, a->tag);
        if(FUS_ARR_SHOW_REFCOUNTS)fprintf(f, " %p:%i", a, a->refcount);
        if(fus_arr_len(a) != 0){
            if(depth < 0)fprintf(f, " ...");
            else{
                fprintf(f, "\n");
                for(int i = a->values_start; i < a->values_end; i++){
                    struct fus_value_t value = a->values[i];
                    print_tabs(f, depth + 1);
                    fus_value_show_recurse(f, value, depth + 1);
                    fprintf(f, "\n");
                }
                print_tabs(f, depth);
            }
        }
        fprintf(f, ")");
    }
}

void fus_arr_show_simple(FILE *f, struct fus_arr_t *a){
    fus_arr_show_recurse(f, a, -1);
}

void fus_arr_show(FILE *f, struct fus_arr_t *a){
    fprintf(f, "arr %p\n", a);
    if(a == NULL)return;
    fprintf(f, "  refcount = %i\n", a->refcount);
    fprintf(f, "  values_size = %i\n", a->values_size);
    fprintf(f, "  values_start = %i\n", a->values_start);
    fprintf(f, "  values_end = %i\n", a->values_end);
    fprintf(f, "  n_values = %i\n", fus_arr_len(a));
    fprintf(f, "  values:\n");
    for(int i = a->values_start; i < a->values_end; i++){
        fprintf(f, "    ");
        fus_value_show_simple(f, a->values[i]);
        fprintf(f, "\n");
    }
}

void fus_arr_attach(struct fus_arr_t *a){
    if(FUS_ARR_DEBUG_ATTACH){
        printf("ATTACH: ");
        fus_arr_show_recurse(stdout, a, 0);
        printf("\n");
    }
    if(a == NULL)return;
    a->refcount++;
}

void fus_arr_detach(struct fus_arr_t *a, bool free_when_refcount_zero){
    if(FUS_ARR_DEBUG_DETACH){
        printf("DETACH (%c): ", free_when_refcount_zero? 'T': 'F');
        fus_arr_show_recurse(stdout, a, 0);
        printf("\n");
    }
    if(a == NULL)return;
    a->refcount--;
    if(a->refcount <= 0){
        if(a->refcount < 0){
            ERR_INFO(); fprintf(stderr, "Negative refcount: %i\n", a->refcount);
        }
        if(free_when_refcount_zero){
            if(FUS_ARR_WARN_FREES)fprintf(stdout, "%s: %i: WARNING: free(%p);\n", __func__, __LINE__, a);
            if(FUS_ARR_SHOW_FREES){
                fprintf(stdout, "Freed: ");
                fus_arr_show_recurse(stdout, a, 0);
                fprintf(stdout, "\n");
            }

            int values_start = a->values_start;
            int values_end = a->values_end;
            struct fus_value_t *values = a->values;

            free(a);

            for(int i = values_start; i < values_end; i++){
                fus_value_detach(values[i], true);
            }
        }
    }
}

int fus_arr_expand(struct fus_arr_t *a, bool left){
    /* Allocates more memory without modifying the array's elements.
    For now, just doubles the allocated memory. */
    if(FUS_ARR_DEBUG_CALLS)printf("%s: %p\n", __func__, a);
    int values_size = a->values_size;
    int new_values_size = values_size * 2;
    struct fus_value_t *new_values = realloc(a->values, sizeof(*new_values) * new_values_size);
    if(new_values == NULL)return 1;

    if(left){
        memcpy(new_values + values_size, new_values, values_size * sizeof(*new_values));
        memset(new_values, 0, values_size * sizeof(*new_values));
        a->values_start += values_size;
    }else{
        memset(new_values + values_size, 0, values_size * sizeof(*new_values));
    }

    a->values_size = new_values_size;
    a->values = new_values;
    return 0;
}

struct fus_value_t fus_arr_get(struct fus_arr_t *a, int i){
    return a->values[a->values_start + i];
}
struct fus_value_t fus_arr_rip(struct fus_arr_t *a, struct fus_t *fus, int i){
    struct fus_value_t value = a->values[a->values_start + i];
    fus_value_detach(value, false);
    a->values[a->values_start + i] = fus_value_name(fus->name_null);
    return value;
}
struct fus_value_t fus_arr_get_first(struct fus_arr_t *a){
    return fus_arr_get(a, a->values_start);
}
struct fus_value_t fus_arr_get_last(struct fus_arr_t *a){
    return fus_arr_get(a, a->values_end - 1);
}

struct fus_value_t *fus_arr_get_ptr(struct fus_arr_t *a, int i){
    return &a->values[a->values_start + i];
}

void fus_arr_set(struct fus_arr_t *a, int i, struct fus_value_t value){
    if(FUS_ARR_DEBUG_CALLS)printf("%s: %p\n", __func__, a);
    fus_value_attach(value);
    fus_value_detach(a->values[a->values_start + i], true);
    a->values[a->values_start + i] = value;
}
void fus_arr_set_first(struct fus_arr_t *a, struct fus_value_t value){
    fus_arr_set(a, a->values_start, value);
}
void fus_arr_set_last(struct fus_arr_t *a, struct fus_value_t value){
    fus_arr_set(a, a->values_end - 1, value);
}

/* "weak" versions of arr_set: don't free the value being overwritten */
void fus_arr_set_weak(struct fus_arr_t *a, int i, struct fus_value_t value){
    if(FUS_ARR_DEBUG_CALLS)printf("%s: %p\n", __func__, a);
    fus_value_attach(value);
    fus_value_detach(a->values[a->values_start + i], false);
    a->values[a->values_start + i] = value;
}
void fus_arr_set_first_weak(struct fus_arr_t *a, struct fus_value_t value){
    fus_arr_set_weak(a, a->values_start, value);
}
void fus_arr_set_last_weak(struct fus_arr_t *a, struct fus_value_t value){
    fus_arr_set_weak(a, a->values_end - 1, value);
}

void fus_arr_drop_n(struct fus_arr_t *a, int n, bool free_when_refcount_zero){
    if(FUS_ARR_DEBUG_CALLS)printf("%s: %p\n", __func__, a);
    int new_end = a->values_end - n;
    for(int i = a->values_start; i < new_end; i++){
        fus_value_detach(a->values[i], free_when_refcount_zero);
    }
    memset(a->values + new_end, 0, n * sizeof(*a->values));
    a->values_end = new_end;
}

void fus_arr_ldrop_n(struct fus_arr_t *a, int n, bool free_when_refcount_zero){
    if(FUS_ARR_DEBUG_CALLS)printf("%s: %p\n", __func__, a);
    int new_start = a->values_start + n;
    for(int i = new_start; i < a->values_end; i++){
        fus_value_detach(a->values[i], free_when_refcount_zero);
    }
    memset(a->values + a->values_start, 0, n * sizeof(*a->values));
    a->values_start = new_start;
}

void fus_arr_clear(struct fus_arr_t *a, bool free_when_refcount_zero){
    fus_arr_drop_n(a, fus_arr_len(a), free_when_refcount_zero);
}

int fus_arr_push(struct fus_arr_t *a, struct fus_value_t value){
    if(FUS_ARR_DEBUG_CALLS)printf("%s: %p\n", __func__, a);
    int new_values_end = a->values_end + 1;
    if(new_values_end >= a->values_size){
        RET_IF_NZ(fus_arr_expand(a, false));
    }
    a->values_end = new_values_end;
    a->values[new_values_end - 1] = value;
    fus_value_attach(value);
    return 0;
}

int fus_arr_pop(struct fus_arr_t *a, struct fus_value_t *value_ptr){
    if(FUS_ARR_DEBUG_CALLS)printf("%s: %p\n", __func__, a);
    RET_IF_NZ(fus_arr_assert_len(a, 1));
    struct fus_value_t value = a->values[a->values_end-1];
    if(value_ptr != NULL){
        (*value_ptr) = value;
        fus_value_detach(value, false);
    }else{
        fus_value_detach(value, true);
    }
    a->values_end--;
    return 0;
}

int fus_arr_lpush(struct fus_arr_t *a, struct fus_value_t value){
    if(FUS_ARR_DEBUG_CALLS)printf("%s: %p\n", __func__, a);
    int new_values_start = a->values_start - 1;
    if(new_values_start < 0){
        RET_IF_NZ(fus_arr_expand(a, true));
        new_values_start = a->values_start - 1;
    }
    a->values_start = new_values_start;
    a->values[new_values_start] = value;
    fus_value_attach(value);
    return 0;
}

int fus_arr_lpop(struct fus_arr_t *a, struct fus_value_t *value_ptr){
    if(FUS_ARR_DEBUG_CALLS)printf("%s: %p\n", __func__, a);
    RET_IF_NZ(fus_arr_assert_len(a, 1));
    struct fus_value_t value = a->values[a->values_start];
    if(value_ptr != NULL){
        (*value_ptr) = value;
        fus_value_detach(value, false);
    }else{
        fus_value_detach(value, true);
    }
    a->values_start++;
    return 0;
}

int fus_arr_swap(struct fus_arr_t *a){
    /* x y --> y x */
    RET_IF_NZ(fus_arr_assert_len(a, 2));
    struct fus_value_t x = a->values[a->values_end-2];
    struct fus_value_t y = a->values[a->values_end-1];
    a->values[a->values_end-2] = y;
    a->values[a->values_end-1] = x;
    return 0;
}

int fus_arr_nip(struct fus_arr_t *a){
    /* x y --> y */
    RET_IF_NZ(fus_arr_assert_len(a, 2));
    struct fus_value_t x = a->values[a->values_end-2];
    struct fus_value_t y = a->values[a->values_end-1];
    fus_value_detach(x, true);
    a->values[a->values_end-2] = y;
    a->values_end--;
    return 0;
}

int fus_arr_tuck(struct fus_arr_t *a){
    /* x y --> y x y */
    RET_IF_NZ(fus_arr_assert_len(a, 2));
    struct fus_value_t x = a->values[a->values_end-2];
    struct fus_value_t y = a->values[a->values_end-1];
    a->values[a->values_end-2] = y;
    a->values[a->values_end-1] = x;
    return fus_arr_push(a, y);
}

int fus_arr_over(struct fus_arr_t *a){
    /* x y --> x y x */
    RET_IF_NZ(fus_arr_assert_len(a, 2));
    struct fus_value_t x = a->values[a->values_end-2];
    return fus_arr_push(a, x);
}

int fus_arr_extend(struct fus_arr_t *a1, struct fus_arr_t *a2){
    /* pushes all of a2's elements onto a1 */
    int a2_len = fus_arr_len(a2);
    int new_values_end = a1->values_end + a2_len;
    while(new_values_end >= a1->values_size){
        RET_IF_NZ(fus_arr_expand(a1, false));
    }
    for(int i = 0; i < a2_len; i++){
        struct fus_value_t value = fus_arr_get(a2, i);
        a1->values[a1->values_end + i] = value;
        fus_value_attach(value);
    }
    a1->values_end = new_values_end;
    return 0;
}

struct fus_arr_t *fus_arr_slice(struct fus_arr_t *a, int i0, int ilen){
    /* returns a sub-array of a, starting at index i0 and with length ilen */
    struct fus_arr_t *slice = fus_arr_create(a->tag, ilen);
    if(slice == NULL)return NULL;
    for(int i = 0; i < ilen; i++){
        fus_arr_set(slice, i, fus_arr_get(a, i0 + i));
    }
    return slice;
}

