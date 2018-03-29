#ifndef _FUS_ARR_H_
#define _FUS_ARR_H_

#include "fus.h"

extern bool FUS_ARR_DEBUG_ATTACH;
extern bool FUS_ARR_DEBUG_DETACH;
extern bool FUS_ARR_DEBUG_CALLS;
extern bool FUS_ARR_SHOW_REFCOUNTS;
extern bool FUS_ARR_WARN_FREES;
extern bool FUS_ARR_SHOW_FREES;


struct fus_arr_t {
    int refcount;
    struct fus_name_t *tag;
    int values_size;
    int values_start;
    int values_end;
    struct fus_value_t *values;
};

struct fus_arr_t *fus_arr_create(struct fus_name_t *tag, int n_values);
struct fus_arr_t *fus_arr_unique(struct fus_arr_t *a);
int fus_arr_mkunique(struct fus_arr_t **a_ptr);
struct fus_name_t *fus_arr_tag(struct fus_arr_t *a);
int fus_arr_len(struct fus_arr_t *a);
int fus_arr_assert_len(struct fus_arr_t *a, int min_len);
int fus_arr_find(struct fus_arr_t *a, struct fus_value_t value);
void fus_arr_show_simple(FILE *f, struct fus_arr_t *a);
void fus_arr_show_recurse(FILE *f, struct fus_arr_t *a, int depth);
void fus_arr_show(FILE *f, struct fus_arr_t *a);
void fus_arr_attach(struct fus_arr_t *a);
void fus_arr_detach(struct fus_arr_t *a, bool free_when_refcount_zero);
int fus_arr_expand(struct fus_arr_t *a, bool left);
struct fus_value_t fus_arr_get(struct fus_arr_t *a, int i);
struct fus_value_t fus_arr_rip(struct fus_arr_t *a, struct fus_t *fus, int i);
struct fus_value_t fus_arr_get_first(struct fus_arr_t *a);
struct fus_value_t fus_arr_get_last(struct fus_arr_t *a);
struct fus_value_t *fus_arr_get_ptr(struct fus_arr_t *a, int i);
void fus_arr_drop_n(struct fus_arr_t *a, int n, bool free_when_refcount_zero);
void fus_arr_ldrop_n(struct fus_arr_t *a, int n, bool free_when_refcount_zero);
void fus_arr_clear(struct fus_arr_t *a, bool free_when_refcount_zero);
void fus_arr_set(struct fus_arr_t *a, int i, struct fus_value_t value);
void fus_arr_set_first(struct fus_arr_t *a, struct fus_value_t value);
void fus_arr_set_last(struct fus_arr_t *a, struct fus_value_t value);
void fus_arr_set_weak(struct fus_arr_t *a, int i, struct fus_value_t value);
void fus_arr_set_first_weak(struct fus_arr_t *a, struct fus_value_t value);
void fus_arr_set_last_weak(struct fus_arr_t *a, struct fus_value_t value);
int fus_arr_push(struct fus_arr_t *a, struct fus_value_t value);
int fus_arr_pop(struct fus_arr_t *a, struct fus_value_t *value_ptr);
int fus_arr_lpush(struct fus_arr_t *a, struct fus_value_t value);
int fus_arr_lpop(struct fus_arr_t *a, struct fus_value_t *value_ptr);
int fus_arr_swap(struct fus_arr_t *a);
int fus_arr_nip(struct fus_arr_t *a);
int fus_arr_tuck(struct fus_arr_t *a);
int fus_arr_over(struct fus_arr_t *a);
int fus_arr_extend(struct fus_arr_t *a1, struct fus_arr_t *a2);
struct fus_arr_t *fus_arr_slice(struct fus_arr_t *a, int i0, int ilen);


#endif