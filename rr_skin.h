#ifndef RR_SKIN_H
#define RR_SKIN_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RR_SKIN_MAX 256
typedef struct RR_SKIN_OPTION {
    char id[96];
    char label[96];
} RR_SKIN_OPTION;

/* Index 0 means the original outfit; catalog entries start at index 1. */
void rr_skin_tick(int selected_index, int selected_choice, int selected_gender, int catalog_v2);
void rr_skeleton_tick(int enabled);
void rr_skin_request_refresh(void);
void rr_skin_restore(void);
int rr_skin_options(RR_SKIN_OPTION* out, int capacity);
int rr_skin_detected_gender(void);
void rr_skin_status(char* out, size_t capacity);
void rr_skeleton_status(char* out, size_t capacity);

#ifdef __cplusplus
}
#endif
#endif
