#ifndef RR_POSE_REBASE_H
#define RR_POSE_REBASE_H

#include <math.h>
#include "rr_game.h"

/* A cached world-space rig can be reused for a short failed read only when
 * the current replicated root is still close to the root sampled with it. */
static inline int rr_pose_rebase_delta(RR_V3 current, RR_V3 sampled,
                                       float max_distance, RR_V3* delta) {
    if (!delta || !isfinite(current.x) || !isfinite(current.y) || !isfinite(current.z) ||
        !isfinite(sampled.x) || !isfinite(sampled.y) || !isfinite(sampled.z) ||
        !(max_distance > 0.0f)) return 0;
    RR_V3 next = { current.x-sampled.x, current.y-sampled.y, current.z-sampled.z };
    float distance2 = next.x*next.x + next.y*next.y + next.z*next.z;
    if (!isfinite(distance2) || distance2 >= max_distance*max_distance) return 0;
    *delta = next;
    return 1;
}

static inline void rr_pose_translate_bones(float (*bone)[3], int count, RR_V3 delta) {
    for (int i = 0; i < count; ++i) {
        if (!isfinite(bone[i][0]) || !isfinite(bone[i][1]) || !isfinite(bone[i][2])) continue;
        bone[i][0] += delta.x;
        bone[i][1] += delta.y;
        bone[i][2] += delta.z;
    }
}

static inline void rr_pose_translate_skin(float (*skin)[12], int count, RR_V3 delta) {
    for (int i = 0; i < count; ++i) {
        if (!isfinite(skin[i][3]) || !isfinite(skin[i][7]) || !isfinite(skin[i][11])) continue;
        skin[i][3] += delta.x;
        skin[i][7] += delta.y;
        skin[i][11] += delta.z;
    }
}

#endif
