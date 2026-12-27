/* Contract tests only. This mock does NOT execute shaders or model Intel HW. */
#include "../drivers/ivb/ivb.h"
#include "../ports/arctian_lab.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
enum { BASE=0x20000000, PTE=0x200000+BASE/1024 };
static uint32_t regs[0x400000/4];
static _Alignas(4096) uint8_t arena[IVB_BYTES];
static IDevice device;
static unsigned writes,submits,ticks;
static bool hang,bad,deny_page,no_ack,stale;
static uint32_t read32(void *ctx,uint32_t off) {
    assert(ctx==regs && off<sizeof regs && !(off&3));
    return regs[off/4];
}
static void write32(void *ctx,uint32_t off,uint32_t x) {
    uint32_t old=read32(ctx,off);
    ++writes;
    if (off==0xa188 && !no_ack) regs[0x130040/4]=x&1;
    if (off==0x20c0) x=0;
    if (off==0x209c || off==0x229c)
        x=(old&~(x>>16))|(x&(x>>16));
    regs[off/4]=x;
    if (off!=0x2030 || !(regs[0x203c/4]&1)) return;
    ++submits;
    if (hang) return;
    assert(old<IVB_RING_BYTES && x==(old+1024)%IVB_RING_BYTES);
    uint32_t *cmd=(uint32_t *)(arena+old);
    assert(cmd[0]==0x7a000003 && cmd[159]==0x7b000005 && cmd[160]==4);
    assert(cmd[173]==BASE+IVB_FENCE && !cmd[175]);
    for (int i=176;i<256;i++) assert(!cmd[i]);
    regs[0x2034/4]=x;
    *(uint32_t *)(arena+IVB_FENCE)=cmd[174]-stale;
    uint32_t *p=(uint32_t *)(arena+IVB_COLOR);
    if (device.status==IVB_VERIFIED) {
        assert(cmd[161]==27648 || cmd[161]==3);
        p[0]=0xff010203;
    } else if (!bad) {
        assert(cmd[161]==6 && p[16*1024+16]==0xff101010);
        p[16*1024+16]=0xff36e89a;
        p[10*1024+44]=0xffd42e78;
    }
}
static uint64_t ms(void *ctx) { (void)ctx; return ticks++; }
static uint64_t page(void *ctx,const void *ptr) {
    (void)ctx;
    uintptr_t offset=(uintptr_t)ptr-(uintptr_t)arena;
    assert(offset<IVB_BYTES && !(offset&4095));
    if (deny_page && offset==4096) return 1ull<<40;
    return 0x100000000ull+offset;
}
static IHost reset_mock(void) {
    memset(&device,0,sizeof device);
    memset(regs,0,sizeof regs);
    regs[0x120008/4]=64;
    regs[0x209c/4]=512;
    regs[0xa180/4]=32;
    writes=submits=ticks=0;
    hang=bad=deny_page=no_ack=stale=false;
    return (IHost){regs,read32,write32,page,ms,arena,sizeof arena,
                   BASE,0x100000,0x8086,0x0166,true};
}
static void packets(void) {
    uint32_t p[257]={0};
    static const uint8_t lengths[]={5,5,1,10,4,2,2,2,2,2,2,6,7,4,6,7,4,2,7,3,
                                    3,5,5,5,7,3,2,2,2,2,14,8,7,5,2,4,7,5,5};
    p[256]=0x12345678;
    assert(!ivb_commands(p,BASE,4,1,1,1));
    assert(!ivb_commands(p,BASE,3,1025,1,1));
    assert(!ivb_commands(p,BASE,32769,1,1,1));
    assert(!ivb_commands(p,BASE+8,3,1,1,1));
    size_t n=ivb_commands(p,BASE,27648,872,650,123);
    unsigned off=0;
    for (unsigned i=0;i<sizeof lengths;i++) {
        assert(off<n && (p[off]>>29)==3);
        assert(lengths[i]==(p[off]==0x69040000?1:(p[off]&255)+2));
        off+=lengths[i];
    }
    assert(off==n && n==176 && p[256]==0x12345678);
    assert(p[103]==BASE+IVB_Z && p[150]==BASE+IVB_VERTEX);
    assert(p[151]==p[150]+24*27648-1 && p[161]==27648 && p[174]==123);
}
static int64_t bridge(const int64_t *m,const int64_t *pt,const uint32_t *idx,
                      const uint32_t *tex,uint32_t *out) {
    assert(m[0]==872 && m[1]==650 && m[2]==1440 && m[3]==1600);
    assert(m[6]==4608 && m[7]==27648);
    return ivb_render(&device,m,pt,idx,tex,out);
}
int main(void) {
    packets();
    IHost h=reset_mock();
    h.device=0x1912;
    assert(ivb_open(&device,&h)==IVB_UNSUPPORTED && !writes);
    h.device=0x0166; h.exclusive=false;
    assert(ivb_open(&device,&h)==IVB_UNSUPPORTED && !writes);
    h.exclusive=true; h.bytes--;
    assert(ivb_open(&device,&h)==IVB_ADDRESS && !writes);
    h=reset_mock(); regs[0x203c/4]=1;
    assert(ivb_open(&device,&h)==IVB_BUSY && writes==2);
    h=reset_mock(); no_ack=true;
    assert(ivb_open(&device,&h)==IVB_WAKE && writes==2);
    h=reset_mock(); regs[PTE/4+IVB_PAGES-1]=123;
    assert(ivb_open(&device,&h)==IVB_ADDRESS && writes==2);
    h=reset_mock(); deny_page=true;
    assert(ivb_open(&device,&h)==IVB_ADDRESS && writes==2);
    h=reset_mock(); bad=true;
    assert(ivb_open(&device,&h)==IVB_BAD_PIXELS && !device.online && !device.mapped);
    assert(!regs[PTE/4] && !regs[0x203c/4] && !regs[0x130040/4]);
    h=reset_mock(); stale=true;
    assert(ivb_open(&device,&h)==IVB_TIMEOUT && device.quarantine);
    h=reset_mock();
    assert(ivb_open(&device,&h)==IVB_VERIFIED && submits==1);
    assert(ivb_open(&device,&h)==IVB_BUSY && regs[PTE/4]==0x15);
    int64_t m[]={8,8,10,1,4,4,3,3};
    int64_t points[]={0,0,10,0,0, 1,0,10,0,0, 0,1,10,0,0};
    uint32_t idx[]={0,1,3},pixels[80]={0};
    static uint32_t tex[65536];
    pixels[8]=42;
    assert(!ivb_render(&device,m,points,idx,tex,pixels) && submits==1);
    idx[2]=2;
    for (int i=0;i<17;i++) assert(ivb_render(&device,m,points,idx,tex,pixels));
    assert(pixels[0]==0xff010203 && pixels[8]==42 && device.tail==2048);
    void *work=calloc(1,kora_lab_bytes());
    assert(work && !kora_lab_start(work,kora_lab_bytes()));
    kora_lab_backend(work,bridge);
    static uint32_t frame[1024*768];
    int64_t e[]={1024,768,1024,20,0,0,0,0};
    assert(!kora_lab_tick(work,frame,1024*768,e) && device.draws==18);
    assert(ivb_close(&device) && !device.mapped && !device.wake && !device.online);
    assert(!regs[PTE/4] && regs[0x209c/4]==512 && !regs[0x229c/4]);
    assert(ivb_open(&device,&h)==IVB_VERIFIED);
    hang=true;
    assert(!kora_lab_tick(work,frame,1024*768,e) && device.status==IVB_TIMEOUT);
    assert(device.quarantine && device.mapped && !device.draws && !ivb_close(&device));
    unsigned last=writes;
    assert(!kora_lab_tick(work,frame,1024*768,e) && writes==last);
    assert(frame[0]==0xff0e0f14);
    free(work);
    puts("IVB mock OK: packets, ownership, GGTT, probe, ring wrap, Studio ABI, timeout and fallback");
}
