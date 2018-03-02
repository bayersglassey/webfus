
#include "fus.h"

struct fus_str_t *fus_str_create(char *data){
    struct fus_str_t *s = calloc(1, sizeof(*s));
    if(s == NULL)return NULL;
    s->refcount = 0;
    s->size = strlen(data);
    s->data = data;
    return s;
}

struct fus_str_t *fus_str_create_dup(const char *data){
    struct fus_str_t *s = calloc(1, sizeof(*s));
    if(s == NULL)return NULL;
    s->refcount = 0;
    s->size = strlen(data);
    s->data = strdup(data);
    return s;
}

void fus_str_set_data(struct fus_str_t *s, char *data){
    free(s->data);
    s->data = data;
    s->size = data == NULL? 0: strlen(data);
}

struct fus_str_t *fus_str_unique(struct fus_str_t *s){
    /* Returns a string with the same data as s, and a refcount of 1.
    That string might be s itself (if its refcount is already 1), or it might
    be a freshly allocated copy. */

    if(s == NULL)return NULL;
    if(s->refcount <= 1){
        if(s->refcount == 0){
            /* "promote" strs with no refcount */
            s->refcount = 1;
        }else if(s->refcount < 0){
            /* This probably doesn't need to be an error, but negative refcounts
            really shouldn't be allowed, so we might as well catch them here */
            ERR_INFO();
            fprintf(stderr, "WARNING: str with negative refcount (%i)\n", s->refcount);
            return NULL;
        }
        return s;
    }
    struct fus_str_t *new_s = fus_str_create_dup(s->data);
    if(new_s == NULL)return NULL;
    fus_str_attach(new_s);
    return new_s;
}

int fus_str_mkunique(struct fus_str_t **s_ptr){
    struct fus_str_t *new_s = fus_str_unique(*s_ptr);
    if(new_s == NULL)return 1;
    *s_ptr = new_s;
    return 0;
}

void fus_str_show_simple(FILE *f, struct fus_str_t *s){
    if(s == NULL)fprintf(f, "<NULL STR>");
    else if(s->data == NULL)fprintf(f, "<NULL STR DATA>");
    else{
        fprintf(f, "\"");
        const char *data = s->data;
        char c;
        while(c = *data, c != '\0'){
            if(c == '\n')fprintf(f, "\\n");
            else if(c == '"')fprintf(f, "\\\"");
            else if(c < ' ')fprintf(f, "\\u%04i", (int)c);
            else fprintf(f, "%c", c);
            data++;
        }
        fprintf(f, "\"");
    }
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

int fus_str_len(struct fus_str_t *s){
    return s == NULL? 0: s->size;
}

int fus_str_find(struct fus_str_t *s1, struct fus_str_t *s2){
    if(s1->data == NULL)return s2->data == NULL? 0: -1;
    char *pos = strstr(s1->data, s2->data);
    return pos == NULL? -1: pos - s1->data;
}

int fus_str_extend(struct fus_str_t *s1, struct fus_str_t *s2){
    if(s1->data == NULL){
        if(s2->data == NULL)return 0;
        char *new_data = strdup(s2->data);
        if(new_data == NULL)return 1;
        fus_str_set_data(s1, new_data);
        return 0;
    }else if(s2->data == NULL){
        return 0;
    }
    int new_size = s1->size + s2->size;
    char *new_data = malloc(new_size + 1);
    if(new_data == NULL)return 1;
    strcpy(new_data, s1->data);
    strcpy(new_data + s1->size, s2->data);
    fus_str_set_data(s1, new_data);
    return 0;
}

struct fus_str_t *fus_str_slice(struct fus_str_t *s, int i0, int ilen){
    if(i0 < 0 || i0 + ilen > s->size)return NULL;
    if(ilen < 0)ilen = 0;
    char *new_data = malloc(ilen + 1);
    if(new_data == NULL)return NULL;
    strncpy(new_data, s->data + i0, ilen);
    return fus_str_create(new_data);
}

