// Experimental ARC host. Requires a Mach-O implementation of the frame ABI.
#import <Cocoa/Cocoa.h>
#include <stdint.h>
extern int64_t kora_desktop_frame(uint32_t *, int64_t *);

@interface KoraView : NSView {
    int64_t ev[8];
    uint32_t *pixels;
}
@end
@implementation KoraView
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)isFlipped { return YES; }
- (void)dealloc { free(pixels); }
- (void)refresh {
    NSSize b=[self convertSizeToBacking:self.bounds.size];
    int64_t w=b.width, h=b.height;
    if (w<1 || h<1 || w>8192 || h>8192) return;
    if (w!=ev[0] || h!=ev[1]) {
        uint32_t *next=realloc(pixels,4*w*h);
        if (!next) return;
        pixels=next; ev[0]=w; ev[1]=h;
    }
    if (!kora_desktop_frame(pixels,ev)) [self setNeedsDisplay:YES];
}
- (void)pointer:(NSEvent *)e pressed:(BOOL)down {
    NSPoint location=[self convertPoint:e.locationInWindow fromView:nil];
    NSPoint p=[self convertPointToBacking:location];
    ev[2]=p.x; ev[3]=p.y; ev[4]=down; [self refresh];
}
- (void)mouseDown:(NSEvent *)e { [self pointer:e pressed:YES]; }
- (void)mouseDragged:(NSEvent *)e { [self pointer:e pressed:YES]; }
- (void)mouseMoved:(NSEvent *)e { [self pointer:e pressed:NO]; }
- (void)mouseUp:(NSEvent *)e { [self pointer:e pressed:NO]; }
- (void)keyDown:(NSEvent *)e {
    if (e.keyCode==53) { [self.window close]; return; }
    if (e.characters.length) ev[5]=[e.characters characterAtIndex:0];
    [self refresh];
}
- (void)drawRect:(NSRect)dirty {
    NSSize size=[self convertSizeToBacking:self.bounds.size];
    if (!pixels || ev[0]!=(int64_t)size.width || ev[1]!=(int64_t)size.height) [self refresh];
    if (!pixels) return;
    CGColorSpaceRef rgb=CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx=CGBitmapContextCreate(pixels,ev[0],ev[1],8,ev[0]*4,rgb,
                                           kCGBitmapByteOrder32Little|kCGImageAlphaNoneSkipFirst);
    if (ctx) {
        CGImageRef image=CGBitmapContextCreateImage(ctx);
        CGContextRef dc=NSGraphicsContext.currentContext.CGContext;
        CGContextSaveGState(dc);
        CGContextTranslateCTM(dc,0,self.bounds.size.height);
        CGContextScaleCTM(dc,1,-1);
        CGContextDrawImage(dc,self.bounds,image);
        CGContextRestoreGState(dc);
        CGImageRelease(image);
        CGContextRelease(ctx);
    }
    CGColorSpaceRelease(rgb);
}
@end
int main(void) {
    @autoreleasepool {
        NSApplication *app=NSApplication.sharedApplication;
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        NSRect rect=NSMakeRect(0,0,800,500);
        NSWindow *w=[[NSWindow alloc] initWithContentRect:rect styleMask:
          NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable
          backing:NSBackingStoreBuffered defer:NO];
        w.releasedWhenClosed=NO; w.title=@"Kora"; w.acceptsMouseMovedEvents=YES;
        w.contentView=[[KoraView alloc] initWithFrame:rect];
        [w makeFirstResponder:w.contentView];
        [NSNotificationCenter.defaultCenter addObserverForName:NSWindowWillCloseNotification
          object:w queue:nil usingBlock:^(NSNotification *note){ [app terminate:nil]; }];
        [w center]; [w makeKeyAndOrderFront:nil]; [app activateIgnoringOtherApps:YES]; [app run];
    }
}
