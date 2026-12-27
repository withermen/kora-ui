#pragma once
#include <stdint.h>
#include <stddef.h>
/* Allocate one persistent, aligned workspace per instance. Pass a distinct
 * packed back buffer to the adapter. Render outside interrupt handlers. */
int64_t kora_lab_bytes(void);
int64_t kora_lab_start(void *work, int64_t bytes);
int64_t kora_lab_tick(void *work, uint32_t *out, int64_t pixel_count, const int64_t event[8]);
extern void gpu_present_backbuffer(const uint32_t *,int,int,int,int,int,int);
static inline int kora_lab_present(void *work,uint32_t *back,int64_t capacity,
        int width,int height,int64_t ms,int mx,int my,int down,int key) {
    const int64_t e[8]={width,height,width,ms,mx,my,down,key};
    int64_t result=kora_lab_tick(work,back,capacity,e);
    if (!result) gpu_present_backbuffer(back,width,height,0,0,width,height);
    return (int)result;
}
typedef int64_t (*kora_draw_fn)(const int64_t *,const int64_t *,const uint32_t *,
                                const uint32_t *,uint32_t *);
void kora_lab_backend(void *work,kora_draw_fn draw);
