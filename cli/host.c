#define _POSIX_C_SOURCE 200809L
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <poll.h>
#include <unistd.h>
#include <dlfcn.h>
#include <string.h>

typedef int64_t Tick(void*,void*,int64_t,int64_t);
#ifdef DEV
static void *module;
static char loaded[128];
static Tick *reload(Tick *old,int *flags) {
    FILE *fp=fopen("build/current","r");
    if(!fp) return old;
    char path[128]={0};
    int ok=fscanf(fp,"%127s",path);
    fclose(fp);
    if(ok!=1 || !strcmp(path,loaded)) return old;
    void *next=dlopen(path,RTLD_NOW|RTLD_LOCAL);
    if(!next){fprintf(stderr,"%s\n",dlerror()); return old;}
    Tick *fn=(Tick*)dlsym(next,"kora_tick");
    if(!fn){dlclose(next);return old;}
    if(module) dlclose(module);
    module=next;
    strcpy(loaded,path);
    *flags|=2;
    fprintf(stderr,"loaded %s\n",path);
    return fn;
}
#else
extern Tick kora_tick;
#endif
static int64_t micros(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec*1000000LL+t.tv_nsec/1000;
}
int main(void){
    Display *d=XOpenDisplay(NULL);
    if(!d){fprintf(stderr,"X11 display unavailable\n");return 1;}
    int s=DefaultScreen(d);
    if(DefaultDepth(d,s)!=24)return 2;
    Window w=XCreateSimpleWindow(d,DefaultRootWindow(d),0,0,800,500,0,0,0x121424);
    XSelectInput(d,w,KeyPressMask|ButtonPressMask|ExposureMask);
    XStoreName(d,w,"Kora Studio");
    Atom wm=XInternAtom(d,"WM_DELETE_WINDOW",False);
    XSetWMProtocols(d,w,&wm,1);
    XMapWindow(d,w);
    void *state=calloc(1,65536),*pixels=calloc(400000,4);
    XImage *im=XCreateImage(d,DefaultVisual(d,s),24,ZPixmap,0,pixels,800,500,32,3200);
    if(!im||!pixels||!state)return 3;
    int flags=1;
    int64_t start=micros();
#ifdef DEV
    Tick *tick=NULL;
    int64_t check=0;
#else
    Tick *tick=kora_tick;
#endif
    struct pollfd fd={ConnectionNumber(d),POLLIN,0};
    for(;;){
        int64_t now=micros()-start;
#ifdef DEV
        if(now>=check){tick=reload(tick,&flags);check=now+80000;}
#endif
        while(XPending(d)){
            XEvent e;
            XNextEvent(d,&e);
            if((e.type==ClientMessage&&(Atom)e.xclient.data.l[0]==wm)||
               (e.type==KeyPress&&XLookupKeysym(&e.xkey,0)==XK_Escape))return 0;
            if(e.type==Expose)flags|=8;
            if(e.type==ButtonPress||e.type==KeyPress)flags|=4;
        }
        if(tick){
            int64_t dirty=tick(state,pixels,now,flags);
            if(dirty||(flags&8)){
                int full=(flags&11)||(dirty&1);
                int x=full?0:64,y=full?0:173;
                XPutImage(d,w,DefaultGC(d,s),im,x,y,x,y,full?800:672,full?500:180);
                XFlush(d);
            }
            flags=0;
        }
        poll(&fd,1,2);
    }
}
