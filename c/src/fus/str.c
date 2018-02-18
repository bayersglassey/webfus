
#include "fus.h"

struct fus_str_t *fus_str_create(int size){
    struct fus_str_t *s = calloc(1, sizeof(*s));
    if(s == NULL)return NULL;
    char *data = calloc(size, 1);
    if(data == NULL)return NULL;
    s->refcount = 0;
    s->size = size;
    s->data = data;
    return s;
}

void fus_str_attach(struct fus_str_t *s){
    if(s == NULL)return;
    s->refcount++;
}

void fus_str_detach(struct fus_str_t *s, bool free_when_refcount_zero){
    if(s == NULL)return;
    s->refcount--;
    if(s->refcount <= 0){
        if(s->refcount < 0){
            ERR_INFO(); fprintf(stderr, "Negative refcount: %i\n", s->refcount);
        }
        if(free_when_refcount_zero){
            printf("%s: %i: WARNING: free(%p); free(%p);\n", __func__, __LINE__, s->data, s);
            free(s->data);
            free(s);
        }
    }
}

