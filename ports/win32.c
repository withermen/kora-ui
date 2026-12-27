// Single resizable top-down BGRA surface. The Roca callback owns the UI.
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <stdint.h>
#include <stdlib.h>

extern int64_t kora_desktop_frame(uint32_t *, int64_t *);
static LRESULT CALLBACK handle(HWND win,UINT msg,WPARAM key,LPARAM arg) {
    static int64_t ev[8];
    static uint32_t *pixels;
    switch (msg) {
        case WM_SIZE: {
            int w=LOWORD(arg), h=HIWORD(arg);
            if (!w || !h || w>8192 || h>8192) return 0;
            uint32_t *p=realloc(pixels,4ull*w*h);
            if (p) { pixels=p; ev[0]=w; ev[1]=h; }
            break;
        }
        case WM_MOUSEMOVE: case WM_LBUTTONUP: case WM_LBUTTONDOWN:
            ev[2]=GET_X_LPARAM(arg); ev[3]=GET_Y_LPARAM(arg);
            ev[4]=(key & MK_LBUTTON)!=0;
            if (msg==WM_LBUTTONDOWN) SetCapture(win);
            if (msg==WM_LBUTTONUP) ReleaseCapture();
            break;
        case WM_KEYDOWN:
            if (key==VK_ESCAPE) { DestroyWindow(win); return 0; }
            ev[5]=key;
            break;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc=BeginPaint(win,&ps);
            if (pixels) {
                BITMAPINFO info={0};
                info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
                info.bmiHeader.biWidth=(LONG)ev[0];
                info.bmiHeader.biHeight=-(LONG)ev[1];
                info.bmiHeader.biPlanes=1;
                info.bmiHeader.biBitCount=32;
                SetDIBitsToDevice(dc,0,0,ev[0],ev[1],0,0,0,ev[1],pixels,&info,DIB_RGB_COLORS);
            }
            EndPaint(win,&ps);
            return 0;
        }
        case WM_DESTROY:
            free(pixels); pixels=NULL; PostQuitMessage(0); return 0;
        default: return DefWindowProc(win,msg,key,arg);
    }
    if (pixels && !kora_desktop_frame(pixels,ev)) InvalidateRect(win,NULL,FALSE);
    return 0;
}
int WINAPI wWinMain(HINSTANCE app,HINSTANCE prev,LPWSTR args,int show) {
    (void)prev; (void)args;
    SetProcessDPIAware();
    WNDCLASS wc={0};
    wc.hInstance=app; wc.lpszClassName=L"KoraFrame"; wc.lpfnWndProc=handle;
    wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    if (!RegisterClass(&wc)) return 1;
    HWND win=CreateWindow(wc.lpszClassName,L"Kora",WS_OVERLAPPEDWINDOW,
                          CW_USEDEFAULT,CW_USEDEFAULT,800,500,NULL,NULL,app,NULL);
    if (!win) return 2;
    ShowWindow(win,show);
    MSG msg;
    while (GetMessage(&msg,NULL,0,0)>0) { TranslateMessage(&msg); DispatchMessage(&msg); }
    return 0;
}
