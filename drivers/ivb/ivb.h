#ifndef KORA_IVB_H
#define KORA_IVB_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* Single owner, polling, Ivy Bridge GT2 only. The host reserves a pinned,
 * page-aligned CPU arena, translates its pages to device-visible addresses,
 * and provides an exclusive, unused, zeroed range of Gen7 GGTT entries. */
enum {
    IVB_RING=0, IVB_RING_BYTES=16384, IVB_HWS=16384, IVB_FENCE=20480,
    IVB_STATE=24576, IVB_VERTEX=32768, IVB_MAX_VERTICES=32768,
    IVB_IMAGE=0x100000, IVB_COLOR=0x140000, IVB_Z=0x440000,
    IVB_BYTES=0x740000, IVB_PAGES=IVB_BYTES/4096,
    IVB_WIDTH=1024, IVB_HEIGHT=768, IVB_TEX=256
};
typedef struct {
    void *context;
    uint32_t (*read)(void *,uint32_t);
    void (*write)(void *,uint32_t,uint32_t);
    uint64_t (*dma_page)(void *,const void *);
    uint64_t (*ms)(void *);
    uint8_t *arena;
    size_t bytes;
    uint32_t base; /* GGTT byte offset, not a CPU pointer */
    uint32_t gtt_bytes; /* bytes in the GGTT page table */
    uint16_t vendor,device;
    bool exclusive;
} IHost;
typedef struct { float x,y,z,w,s,t; } IVertex;
typedef enum {
    IVB_OFF, IVB_UNSUPPORTED, IVB_BUSY, IVB_ADDRESS, IVB_WAKE, IVB_SETUP,
    IVB_TIMEOUT, IVB_BAD_PIXELS, IVB_VERIFIED, IVB_FAULT
} IStatus;
typedef struct {
    IHost io;
    IStatus status;
    uint32_t seq,tail,draws;
    bool mapped,online,quarantine,wake;
    uint32_t saved[6];
} IDevice;
/* No entry point accepts a raw command stream from the application. */
IStatus ivb_open(IDevice *dev,const IHost *io);
bool ivb_close(IDevice *dev);
bool ivb_render(IDevice *dev,const int64_t *params,const int64_t *points,
                const uint32_t *indices,const uint32_t *map,uint32_t *screen);
/* For diagnostics, packet generation only. Output is bounded to 256 words. */
size_t ivb_commands(uint32_t out[256],uint32_t base,uint32_t vertices,
                    uint32_t w,uint32_t h,uint32_t seq);
void ivb_state(uint8_t *arena,uint32_t base,uint32_t w,uint32_t h);
#endif
