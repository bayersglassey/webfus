#ifndef _FUS_UTIL_H_
#define _FUS_UTIL_H_


int INT_MIN(int a, int b);
int INT_MAX(int a, int b);

int INT_POW(int base, int exp);
int INT_QUO(int a, int b);
int INT_REM(int a, int b);

#define ERR_INFO() fprintf(stderr, "%s: %i: ", __func__, __LINE__)

#define RET_IF_NZ(x) {int e=(x); if(e){ERR_INFO(); fprintf(stderr, "RET_IF_NZ caught %i\n", e); return e;}}

#define RET_NULL_IF_NZ(x) {int e=(x); if(e){ERR_INFO(); fprintf(stderr, "RET_NULL_IF_NZ caught %i\n", e); return NULL;}}

#define RET_1_IF_NULL(x) {if((x) == NULL){ERR_INFO(); fprintf(stderr, "RET_1_IF_NULL caught NULL\n"); return 1;}}

#define RET_IF_SDL_ERR(x) {int e=(x); if(e < 0){ERR_INFO(); fprintf(stderr, "SDL error: %s\n", SDL_GetError()); return 2;}}

char *load_file(const char *filename);



size_t strnlen(const char *s, size_t maxlen);
char *strdup(const char *s1);
char *strndup(const char *s1, size_t len);
void print_tabs(FILE *f, int depth);

#endif