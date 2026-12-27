#include "../ports/arctian_lab.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
enum { W=1024,H=768,PITCH=1024 };
static unsigned frames;
static uint32_t back[H*(PITCH+2)];
void gpu_present_backbuffer(const uint32_t *bb,int w,int h,int x,int y,int rw,int rh) {
    assert(bb==back && w==W && h==H && x==0 && y==0 && rw==W && rh==H);
    ++frames;
}
int main(void) {
    int64_t bytes=kora_lab_bytes();
    assert(bytes>26384000 && bytes<30000000);
    void *mem=calloc(1,bytes);
    assert(mem && kora_lab_start(mem,bytes-1)<0 && !kora_lab_start(mem,bytes));
    assert(kora_lab_present(mem,back,W*H-1,W,H,0,0,0,0,0)<0 && frames==0);
    assert(!kora_lab_present(mem,back,W*H,W,H,0,0,0,0,0));
    assert(back[0]==0xff0e0f14 && back[H*W-1]==0xff0e0f14);
    uint32_t before=back[W*64*3+750];
    assert(!kora_lab_present(mem,back,W*H,W,H,40,912,187,1,0));
    assert(!kora_lab_present(mem,back,W*H,W,H,80,912,187,0,0));
    assert(frames==3 && before!=back[W*64*3+750]);
    memset(back,0xA5,sizeof back);
    int64_t e[8]={W,H,PITCH+2,120,800,186,1,0};
    assert(!kora_lab_tick(mem,back,H*(W+2),e));
    for(int j=0;j<H;j++) {
        assert(back[j*(PITCH+2)+W]==0xA5A5A5A5);
        assert(back[j*(PITCH+2)+W+1]==0xA5A5A5A5);
    }
    assert(!kora_lab_present(mem,back,W*H,W,H,160,800,186,0,0));
    FILE *f=fopen("build/hd4000.bgra","wb");
    assert(f && fwrite(back,4,W*H,f)==W*H);
    fclose(f); free(mem);
    printf("Framebuffer mock 1024x768, 4096 B pitch, padded stride, tabs and bounds OK. Workspace %lld bytes.\n",(long long)bytes);
}
