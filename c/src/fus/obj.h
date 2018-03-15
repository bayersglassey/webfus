#ifndef _FUS_OBJ_H_
#define _FUS_OBJ_H_

#include "fus.h"


struct fus_arr_t *fus_obj_create(struct fus_t *fus, struct fus_arr_t *keys);
int fus_obj_add(struct fus_arr_t *a, struct fus_name_t *key, struct fus_value_t value);
int fus_obj_extend(struct fus_arr_t *a, struct fus_t *fus, struct fus_arr_t *keys);
int fus_obj_get(struct fus_arr_t *a, struct fus_name_t *name, struct fus_value_t *value_ptr);
int fus_obj_rip(struct fus_arr_t *a, struct fus_t *fus, struct fus_name_t *name, struct fus_value_t *value_ptr);
int fus_obj_set(struct fus_arr_t *a, struct fus_name_t *name, struct fus_value_t value);
struct fus_value_t fus_obj_get_i(struct fus_arr_t *a, int i);
struct fus_value_t fus_obj_rip_i(struct fus_arr_t *a, struct fus_t *fus, int i);
void fus_obj_set_i(struct fus_arr_t *a, int i, struct fus_value_t value);


#endif