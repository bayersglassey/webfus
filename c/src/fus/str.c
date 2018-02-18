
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

void fus_str_show_simple(struct fus_str_t *s){
    if(s == NULL)printf("<NULL STR>");
    else if(s->data == NULL)printf("<NULL STR DATA>");
    else{
        printf("\"");
        const char *data = s->data;
        char c;
        while(c = *data, c != '\0'){
            if(c == '\n')printf("\\n");
            else if(c == '"')printf("\\\"");
            else if(c < ' ')printf("\\u%04i", (int)c);
            else printf("%c", c);
            data++;
        }
        printf("\"");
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

