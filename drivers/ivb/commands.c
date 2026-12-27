/* Intel Gen7, linear BGRA8 color and sampler, Y tiled D32 depth.
 * See Intel Ivy Bridge PRM vols 2 and 3. SIMD16 program and setup
 * adapted from IGT lib/rendercopy_gen7.c. See licenses/IGT-COPYING. */
#include "ivb.h"
enum {
    TABLE=0, TARGET=64, IMAGE=128, BLEND=192, CC=256, SAMPLER=320,
    DEPTH=384, CODE=448
};
/* SIMD16 pixel program. PLN interpolates texel coordinates from the
 * setup engine, SEND samples texture binding 1, four MOVs route RGBA
 * into the render target message, final SEND writes binding 0 + EOT. */
static const uint32_t fragment[32]={
    0x0080005a,0x2e2077bd,0x000000c0,0x008d0040,
    0x0080005a,0x2e6077bd,0x000000d0,0x008d0040,
    0x02800031,0x21801fa9,0x008d0e20,0x08840001,
    0x00800001,0x2e2003bd,0x008d0180,0,
    0x00800001,0x2e6003bd,0x008d01c0,0,
    0x00800001,0x2ea003bd,0x008d0200,0,
    0x00800001,0x2ee003bd,0x008d0240,0,
    0x05800031,0x20001fa8,0x008d0e20,0x90031000
};
static void surface(uint32_t *p,uint32_t addr,uint32_t w,uint32_t h,uint32_t pitch) {
    p[0]=(1u<<29)|(0xc0u<<18); p[1]=addr;
    p[2]=(w-1)|((h-1)<<16); p[3]=pitch-1;
}
void ivb_state(uint8_t *arena,uint32_t base,uint32_t w,uint32_t h) {
    uint32_t *s=(uint32_t *)(arena+IVB_STATE);
    for (unsigned i=0;i<256;i++) s[i]=0;
    s[TABLE/4]=TARGET; s[TABLE/4+1]=IMAGE;
    surface(s+TARGET/4,base+IVB_COLOR,w,h,IVB_WIDTH*4);
    surface(s+IMAGE/4,base+IVB_IMAGE,IVB_TEX,IVB_TEX,IVB_TEX*4);
    s[BLEND/4]=0x31; s[BLEND/4+1]=3; /* one, zero, clamp */
    s[CC/4+1]=0x3f800000; /* 0..1 */
    s[SAMPLER/4+3]=(1u<<10)|(2u<<6)|(2u<<3)|2; /* texel coords, clamp */
    s[DEPTH/4+2]=(1u<<31)|(2u<<27)|(1u<<26); /* less, write */
    for (unsigned j=0;j<32;j++) s[CODE/4+j]=fragment[j];
}
_Static_assert(sizeof(IVertex)==24,"vertex pitch");
_Static_assert(IVB_VERTEX+IVB_MAX_VERTICES*24<=IVB_IMAGE,"geometry overlap");
_Static_assert(IVB_Z+IVB_WIDTH*IVB_HEIGHT*4<=IVB_BYTES,"depth overflow");
size_t ivb_commands(uint32_t out[256],uint32_t base,uint32_t vertices,
                    uint32_t w,uint32_t h,uint32_t seq) {
    if (!out || !vertices || vertices>IVB_MAX_VERTICES || vertices%3 ||
        !w || !h || w>IVB_WIDTH || h>IVB_HEIGHT || !seq ||
        (base&4095) || base>0xffffffffu-IVB_BYTES) return 0;
    uint32_t *p=out;
    const uint32_t state=(base+IVB_STATE)|1;
#define EMIT(...) do { const uint32_t a[]={__VA_ARGS__}; \
    for (unsigned n=0;n<sizeof(a)/sizeof(a[0]);n++) *p++=a[n]; } while (0)
    /* Serialize before state cache invalidation on IVB. */
    EMIT(0x7a000003,0x101081,0,0,0);
    EMIT(0x7a000003,0x100c1e,0,0,0);
    EMIT(0x69040000); /* 3D */
    EMIT(0x61010008,0,state,state,0,state,0,1,0,1);
    EMIT(0x790d0002,0,0,0, 0x78180000,1);
    EMIT(0x79160000,8); /* PS push constant space */
    EMIT(0x78300000,0x02010040,0x78310000,0x04000000,
         0x78320000,0x04000000,0x78330000,0x02000000);
    /* Screen-space VUE from vertex fetch. Disable programmable geometry. */
    EMIT(0x78100004,0,0,0,0,0, 0x781b0005,0,0,0,0,0,0);
    EMIT(0x781c0002,0,0,0, 0x781d0004,0,0,0,0,0, 0x78110005,0,0,0,0,0,0);
    EMIT(0x78120002,0,0,0, 0x78210000,0);
    EMIT(0x78130005,1u<<12,1u<<29,2u<<25,0,0,0);
    EMIT(0x78140001,0x20000800,0, 0x781e0001,0,0);
    /* Depth stall, cache flush, stall before depth buffer changes. */
    EMIT(0x7a000003,0x102000,0,0,0, 0x7a000003,0x100001,0,0,0,
         0x7a000003,0x102000,0,0,0);
    EMIT(0x78050005,0x30040000|(IVB_WIDTH*4-1),base+IVB_Z,
         ((w-1)<<4)|((h-1)<<18),0,0,0);
    EMIT(0x78040001,0x3f800000,0);
    EMIT(0x78250000,DEPTH|1,0x78240000,BLEND|1,0x78230000,CC);
    EMIT(0x782f0000,SAMPLER,0x781f000c,0x400810,0,0,0,0,0,0,0,0,0,0,0,0);
    EMIT(0x78200006,CODE,0x08080000,0,0x28000402,6u<<16,0,0);
    /* Header, position float4, texture coordinates float2. */
    EMIT(0x78090005,0x02000000,0x22220000,0x02000000,0x11110000,
         0x02850010,0x11230000);
    EMIT(0x78080003,0x4018,base+IVB_VERTEX,base+IVB_VERTEX+24*vertices-1,0);
    EMIT(0x782a0000,TABLE,0x79000002,0,(w-1)|((h-1)<<16),0);
    EMIT(0x7b000005,4,vertices,0,1,0,0); /* TRILIST */
    /* Render/depth flush, then CS-stalled GGTT immediate fence. */
    EMIT(0x7a000003,0x101081,0,0,0, 0x7a000003,0x01104002,base+IVB_FENCE,seq,0);
    if ((p-out)&1) *p++=0;
#undef EMIT
    return (size_t)(p-out);
}
