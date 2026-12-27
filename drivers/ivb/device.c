/* Kora's polling RCS driver for a cold, exclusively reserved Gen7 GT.
 * Single trusted caller. No system includes beyond freestanding C headers. */
#include "ivb.h"
enum {
    TAIL=0x2030, HEAD=0x2034, START=0x2038, CTL=0x203c, MODE=0x209c,
    INSTPM=0x20c0, GFX=0x229c, HWS=0x4080, WAKE=0xa188, ACK=0x130040,
    ECO=0xa180, FIFO=0x120008, FLUSH=0x101008, GTT=0x200000,
    IDLE=512, STOP=256, SIZE=IVB_RING_BYTES-4096, SLOT=1024
};
static uint32_t get(IDevice *d,uint32_t r) {
    return d->io.read(d->io.context,r);
}
static void put(IDevice *d,uint32_t r,uint32_t x) {
    d->io.write(d->io.context,r,x);
}
static bool wait_reg(IDevice *d,uint32_t r,uint32_t mask,uint32_t val) {
    uint64_t start=d->io.ms(d->io.context);
    for (unsigned i=0;i<2000000;i++) {
        uint32_t v=get(d,r);
        if (v==0xffffffff) return false;
        if ((v&mask)==val) return true;
        if (!(i&255) && d->io.ms(d->io.context)-start>=100) break;
        __asm__ volatile ("pause");
    }
    return false;
}
static bool space(IDevice *d) {
    uint32_t n=get(d,FIFO);
    return n!=0xffffffff && (n&127)>=32;
}
static void sync_cpu(void) { __asm__ volatile ("mfence" ::: "memory"); }
static void flush_lines(uint8_t *p,unsigned len) {
    for (unsigned i=0;i<len;i+=64)
        __asm__ volatile ("clflush (%0)" :: "r"(p+i) : "memory");
    sync_cpu();
}
static uint32_t slot(IDevice *d,unsigned page) {
    return GTT+d->io.base/1024+page*4;
}
static void invalidate(IDevice *d) {
    put(d,FLUSH,1);
    (void)get(d,FLUSH);
}
static bool map_pages(IDevice *d) {
    IHost *h=&d->io;
    /* Check the entire reservation before changing the first PTE. Keep
     * staged PTEs in the arena's ring pages until the RCS is initialized. */
    uint32_t *pte=(uint32_t *)h->arena;
    for (unsigned i=0;i<IVB_PAGES;i++) {
        if (get(d,slot(d,i))!=0) return false;
        uint64_t pa=h->dma_page(h->context,h->arena+i*4096);
        if (!pa || (pa&4095) || pa>>40) return false;
        pte[i]=(uint32_t)pa|((pa>>28)&0xff0)|5; /* LLC + valid */
    }
    d->mapped=true;
    for (unsigned i=0;i<IVB_PAGES;i++) put(d,slot(d,i),pte[i]);
    invalidate(d);
    for (unsigned i=0;i<IVB_PAGES;i++)
        if (get(d,slot(d,i))!=pte[i]) return false;
    return true;
}
static bool freeze(IDevice *d) {
    d->quarantine=true;
    d->status=IVB_TIMEOUT;
    return false;
}
bool ivb_close(IDevice *d) {
    if (!d || d->quarantine) return false;
    if (d->online) {
        if (!space(d) || !wait_reg(d,MODE,IDLE,IDLE)) return freeze(d);
        put(d,MODE,(STOP<<16)|STOP);
        if (!wait_reg(d,MODE,STOP|IDLE,STOP|IDLE)) return freeze(d);
        put(d,CTL,0);
        if (!wait_reg(d,CTL,1,0)) return freeze(d);
        put(d,HEAD,0);
        put(d,TAIL,0);
        put(d,START,d->saved[0]);
        put(d,HWS,d->saved[1]);
        put(d,GFX,0x28000000|(d->saved[2]&0x2800));
        put(d,CTL,d->saved[3]);
        put(d,MODE,(STOP<<16)|(d->saved[4]&STOP));
        (void)get(d,MODE);
        d->online=false;
    }
    if (d->mapped) {
        for (unsigned i=0;i<IVB_PAGES;i++) put(d,slot(d,i),0);
        invalidate(d);
        for (unsigned i=0;i<IVB_PAGES;i++)
            if (get(d,slot(d,i))) return freeze(d);
        d->mapped=false;
    }
    if (d->wake) {
        put(d,WAKE,0x10000);
        d->wake=false;
    }
    if (d->status==IVB_VERIFIED) d->status=IVB_OFF;
    return true;
}
static IStatus fail(IDevice *d,IStatus status) {
    d->status=status;
    ivb_close(d);
    return d->status;
}
static bool submit(IDevice *d,unsigned w,unsigned h,unsigned count) {
    uint8_t *a=d->io.arena;
    uint32_t *packet=(uint32_t *)(a+d->tail);
    volatile uint32_t *fence=(volatile uint32_t *)(a+IVB_FENCE);
    if (++d->seq==0) d->seq=1;
    *fence=0;
    ivb_state(a,d->io.base,w,h);
    size_t n=ivb_commands(packet,d->io.base,count,w,h,d->seq);
    if (!n || n>SLOT/4 || !space(d)) {
        fail(d,IVB_FAULT);
        return false;
    }
    /* MI_NOOP padding. No packet crosses a page or the ring wrap. */
    while (n<SLOT/4) packet[n++]=0;
    flush_lines(a+d->tail,SLOT);
    flush_lines(a+IVB_FENCE,64);
    flush_lines(a+IVB_STATE,1024);
    flush_lines(a+IVB_VERTEX,count*sizeof(IVertex));
    flush_lines(a+IVB_IMAGE,IVB_TEX*IVB_TEX*4);
    flush_lines(a+IVB_COLOR,h*IVB_WIDTH*4);
    flush_lines(a+IVB_Z,IVB_WIDTH*IVB_HEIGHT*4);
    d->tail=(d->tail+SLOT)%IVB_RING_BYTES;
    put(d,TAIL,d->tail);
    (void)get(d,TAIL);
    if (!wait_reg(d,HEAD,0x1fffc,d->tail) ||
        !wait_reg(d,MODE,IDLE,IDLE)) return freeze(d);
    flush_lines(a+IVB_FENCE,64);
    if (*fence!=d->seq || fence[1]!=0) return freeze(d);
    flush_lines(a+IVB_COLOR,h*IVB_WIDTH*4);
    return true;
}
static void clear_z(uint8_t *a) {
    uint32_t *z=(uint32_t *)(a+IVB_Z);
    for (unsigned i=0;i<IVB_WIDTH*IVB_HEIGHT;i++) z[i]=0x3f800000;
}
static bool probe(IDevice *d) {
    uint8_t *a=d->io.arena;
    IVertex *v=(IVertex *)(a+IVB_VERTEX);
    uint32_t *tex=(uint32_t *)(a+IVB_IMAGE), *p=(uint32_t *)(a+IVB_COLOR);
    const uint32_t bg=0xff101010,front=0xff36e89a,back=0xffd42e78;
    for (unsigned i=0;i<IVB_TEX*IVB_TEX;i++)
        tex[i]=(i%IVB_TEX<128)?front:back;
    for (unsigned i=0;i<IVB_WIDTH*64;i++) p[i]=bg;
    clear_z(a);
    /* Draw the farther triangle last. A color-only fill will fail this test. */
    v[0]=(IVertex){8,8,.2f,1,32,32};
    v[1]=(IVertex){40,8,.2f,1,32,32};
    v[2]=(IVertex){8,40,.2f,1,32,32};
    v[3]=(IVertex){4,4,.8f,1,190,32};
    v[4]=(IVertex){60,4,.8f,1,190,32};
    v[5]=(IVertex){4,60,.8f,1,190,32};
    if (!submit(d,64,64,6)) return false;
    if (p[16*IVB_WIDTH+16]!=front || p[10*IVB_WIDTH+44]!=back ||
        p[60*IVB_WIDTH+60]!=bg) {
        fail(d,IVB_BAD_PIXELS);
        return false;
    }
    return true;
}
IStatus ivb_open(IDevice *d,const IHost *h) {
    /* Always pass a fresh, zero-initialized device. Never reuse on timeout. */
    if (!d || !h) return IVB_UNSUPPORTED;
    if (d->quarantine || d->wake || d->mapped || d->online) return IVB_BUSY;
    *d=(IDevice){.io=*h};
    if (h->vendor!=0x8086 || (h->device!=0x0166 && h->device!=0x0162) ||
        !h->exclusive || !h->read || !h->write || !h->dma_page || !h->ms)
        return d->status=IVB_UNSUPPORTED;
    if (!h->arena || ((uintptr_t)h->arena&4095) || h->bytes<IVB_BYTES ||
        h->base<4096 || (h->base&4095) || h->gtt_bytes>0x200000 ||
        h->base/1024+IVB_PAGES*4>h->gtt_bytes)
        return d->status=IVB_ADDRESS;
    if (get(d,ACK)&1) return d->status=IVB_BUSY;
    put(d,WAKE,0x10001);
    d->wake=true;
    if (!wait_reg(d,ACK,1,1) || !(get(d,ECO)&32)) return fail(d,IVB_WAKE);
    if ((get(d,CTL)&1) || get(d,HEAD) || get(d,TAIL) || (get(d,GFX)&512) ||
        !wait_reg(d,MODE,IDLE,IDLE) || !space(d)) return fail(d,IVB_BUSY);
    if (!map_pages(d)) return fail(d,IVB_ADDRESS);
    for (unsigned i=0;i<IVB_STATE;i++) h->arena[i]=0;
    flush_lines(h->arena,IVB_STATE);
    d->saved[0]=get(d,START);
    d->saved[1]=get(d,HWS);
    d->saved[2]=get(d,GFX);
    d->saved[3]=get(d,CTL);
    d->saved[4]=get(d,MODE);
    d->online=true;
    put(d,MODE,(STOP<<16)|STOP);
    if (!wait_reg(d,MODE,STOP|IDLE,STOP|IDLE)) return fail(d,IVB_SETUP);
    put(d,GFX,0x28002800);
    put(d,HWS,h->base+IVB_HWS);
    put(d,INSTPM,0x02200220);
    if (!wait_reg(d,INSTPM,32,0)) return fail(d,IVB_SETUP);
    put(d,HEAD,0);
    put(d,TAIL,0);
    put(d,START,h->base);
    if (get(d,START)!=h->base || get(d,HWS)!=h->base+IVB_HWS)
        return fail(d,IVB_SETUP);
    put(d,CTL,SIZE|1);
    if (!wait_reg(d,CTL,0x1ff001,SIZE|1)) return fail(d,IVB_SETUP);
    put(d,MODE,STOP<<16);
    if (!wait_reg(d,MODE,STOP,0)) return fail(d,IVB_SETUP);
    if (probe(d)) d->status=IVB_VERIFIED;
    return d->status;
}
bool ivb_render(IDevice *d,const int64_t *m,const int64_t *points,
                const uint32_t *indices,const uint32_t *map,uint32_t *screen) {
    if (!d || d->status!=IVB_VERIFIED || !d->online || !m || !points ||
        !indices || !map || !screen) return false;
    int64_t w=m[0],h=m[1],stride=m[2],focal=m[3],cx=m[4],cy=m[5];
    if (w<1 || w>IVB_WIDTH || h<1 || h>IVB_HEIGHT || stride<w ||
        stride>16384 || focal<1 || focal>65536 || cx<0 || cy<0 || cx>w ||
        cy>h || m[6]<1 || m[6]>IVB_MAX_VERTICES || m[7]<3 ||
        m[7]>IVB_MAX_VERTICES || m[7]%3) return false;
    uint8_t *a=d->io.arena;
    IVertex *v=(IVertex *)(a+IVB_VERTEX);
    for (int i=0;i<m[7];i++) {
        if (indices[i]>=m[6]) return false;
        const int64_t *p=points+5*indices[i];
        if (p[2]<1 || p[2]>16384 || p[3]<0 || p[3]>1024 ||
            p[4]<0 || p[4]>1024) return false;
        float r=1.f/p[2], x=cx+focal*(float)p[0]*r, y=cy+focal*(float)p[1]*r;
        if (x<0 || x>w || y<0 || y>h) return false;
        v[i]=(IVertex){x,y,1.f-r,1,p[3]*(255.f/1024)+.5f,p[4]*(255.f/1024)+.5f};
    }
    uint32_t *tex=(uint32_t *)(a+IVB_IMAGE),*p=(uint32_t *)(a+IVB_COLOR);
    for (int i=0;i<IVB_TEX*IVB_TEX;i++) tex[i]=map[i];
    for (int y=0;y<h;y++) for (int x=0;x<w;x++) p[y*IVB_WIDTH+x]=screen[y*stride+x];
    clear_z(a);
    if (!submit(d,w,h,m[7])) return false;
    for (int y=0;y<h;y++) for (int x=0;x<w;x++) screen[y*stride+x]=p[y*IVB_WIDTH+x];
    d->draws++;
    return true;
}
