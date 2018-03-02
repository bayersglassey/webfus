#ifndef _FUS_STR_H_
#define _FUS_STR_H_

#include "fus.h"


struct fus_str_t {
    int refcount;
    int size;
    char *data;
};

struct fus_str_t *fus_str_create(char *data);
struct fus_str_t *fus_str_create_dup(const char *data);
void fus_str_set_data(struct fus_str_t *s, char *data);
struct fus_str_t *fus_str_unique(struct fus_str_t *s);
int fus_str_mkunique(struct fus_str_t **s_ptr);
void fus_str_show_simple(FILE *f, struct fus_str_t *s);
void fus_str_attach(struct fus_str_t *s);
void fus_str_detach(struct fus_str_t *s, bool free_when_refcount_zero);
int fus_str_len(struct fus_str_t *s);
int fus_str_find(struct fus_str_t *s1, struct fus_str_t *s2);
int fus_str_extend(struct fus_str_t *s1, struct fus_str_t *s2);
struct fus_str_t *fus_str_slice(struct fus_str_t *s, int i0, int ilen);



#endif