/* Arctian-specific, temporary boot demonstration. No UI work in an IRQ. */
#include "gpu.h"
#include "backbuffer.h"
#include "alloc.h"
#include "clock.h"
#include "serial.h"
#include "paging.h"
#include "arctian_lab.h"
#include "ivb.h"

static IDevice device;
#ifdef KORA_IVB_EXCLUSIVE
static uint32_t read32(void *p,uint32_t r) {
    return *(volatile uint32_t *)((uint8_t *)p+r);
}
static void write32(void *p,uint32_t r,uint32_t x) {
    *(volatile uint32_t *)((uint8_t *)p+r)=x;
}
static uint64_t physical(void *unused,const void *ptr) {
    (void)unused;
    return vmm_translate(vmm_current(),(uintptr_t)ptr);
}
static uint64_t uptime(void *unused) {
    (void)unused;
    return clock_uptime_ms();
}
static int64_t draw(const int64_t *m,const int64_t *points,const uint32_t *idx,
                    const uint32_t *tex,uint32_t *pixels) {
    return ivb_render(&device,m,points,idx,tex,pixels);
}
static void *try_intel(void *work) {
    gpu_drv_t *g=gpu_active();
    if (!g || g->vendor_id!=0x8086 || (g->device_id!=0x0166 && g->device_id!=0x0162)
        || g->bus!=0 || g->slot!=2 || g->func!=0 || !g->mmio_virt ||
        (pci_config_readw(0,2,0,4)&6)!=6) {
        serial_puts("KORA_IVB unsupported or no BAR\n");
        return NULL;
    }
    unsigned ggms=(pci_config_readw(0,2,0,0x50)>>8)&3;
    if ((ggms!=1 && ggms!=2) || g->mmio_size<0x200000+(ggms<<20)) {
        serial_puts("KORA_IVB invalid GGTT size\n");
        return NULL;
    }
    void *raw=kmalloc(IVB_BYTES+4095);
    if (!raw) return NULL;
    IHost host={
        .context=(void *)(uintptr_t)g->mmio_virt,
        .read=read32,.write=write32,.dma_page=physical,.ms=uptime,
        .arena=(uint8_t *)(((uintptr_t)raw+4095)&~(uintptr_t)4095),
        .bytes=IVB_BYTES,.base=0x20000000,.gtt_bytes=ggms<<20,
        .vendor=g->vendor_id,.device=g->device_id,.exclusive=true
    };
    IStatus result=ivb_open(&device,&host);
    serial_printf("KORA_IVB device=%x probe=%u\n",g->device_id,(unsigned)result);
    if (result==IVB_VERIFIED) kora_lab_backend(work,draw);
    return raw;
}
#endif
void kora_studio_boot(void) {
    int w=backbuffer_width(),h=backbuffer_height();
    uint32_t *p=backbuffer_ptr();
    if (!p || w<320 || h<200 || w>8192 || h>8192) return;
    int64_t size=kora_lab_bytes();
    void *work=kmalloc(size);
    if (!work) { serial_puts("KORA no workspace\n"); return; }
    if (kora_lab_start(work,size)) { kfree(work); return; }
    void *raw=NULL;
#ifdef KORA_IVB_EXCLUSIVE
    raw=try_intel(work);
#endif
    for (int i=0;i<3;i++) {
        unsigned prev=device.draws;
        int rc=kora_lab_present(work,p,(int64_t)w*h,w,h,50*i,0,0,0,0);
        if (rc) { serial_printf("KORA error=%d\n",rc); break; }
        serial_printf("KORA_FRAME %dx%d backend=%s draws=%u status=%u\n",
                      w,h,device.draws>prev?"IVB":"CPU",device.draws,(unsigned)device.status);
    }
    if (ivb_close(&device)) {
        if (raw) kfree(raw);
    } else serial_puts("KORA_IVB quarantine until reboot\n");
    kfree(work);
    clock_sleep_ms(1800);
    backbuffer_clear(0x0E0B12);
    serial_puts("KORA_DONE\n");
}
