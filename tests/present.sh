#!/bin/bash
# The display step alone: a frame with odd transparency values must reach the window opaque, with its colours unchanged.
cd "$(dirname "$0")/.."; O=build/t/present; mkdir -p $O
python3 -I - "${1:-third_party/daisy/w64}" > $O/p.m <<'P'
import sys
g=open(sys.argv[1]+'/d9glue.m').read(); d=open(sys.argv[1]+'/d3d11.m').read()
a=g.index('#import <IOSurface/IOSurface.h>'); b=g.index('void pe2_layer_trace('); c=d.index('static void present_draw('); e=d.index('M(IDXGISwapChain, Present, ')
print('#import <Cocoa/Cocoa.h>\n#import <QuartzCore/QuartzCore.h>\n#import <Metal/Metal.h>\nstatic id<MTLDevice> g_dev; static id<MTLRenderPipelineState> g_blitp; static id<MTLCommandBuffer> g_pcb;\nstatic id<MTLCommandBuffer> cb(void) { return g_pcb; }')
print(g[a:b]); print(d[c:e])
print(r'''
static int near_(int a, int b) { return abs(a - b) <= 1; }
#include <execinfo.h>
#include <signal.h>
static void seg(int n) { void *a[40]; backtrace_symbols_fd(a, backtrace(a, 40), 1); _exit(3); }
int main(void) { @autoreleasepool { signal(SIGSEGV, seg); signal(SIGBUS, seg); setvbuf(stdout, 0, _IONBF, 0); g_dev = MTLCreateSystemDefaultDevice(); id<MTLCommandQueue> q = [g_dev newCommandQueue]; int bad = 0;
  MTLPixelFormat fs[] = {MTLPixelFormatRGBA8Unorm, MTLPixelFormatBGRA8Unorm, MTLPixelFormatRGBA8Unorm_sRGB, MTLPixelFormatBGRA8Unorm_sRGB};
  for (int k = 0; k < 4; k++) { MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fs[k] width:64 height:64 mipmapped:NO]; d.usage = MTLTextureUsageShaderRead; id<MTLTexture> t = [g_dev newTextureWithDescriptor:d];
    static uint8_t px[64 * 64 * 4]; for (int i = 0; i < 64 * 64; i++) { uint8_t *p = px + 4 * i; int bg = k & 1; p[bg ? 2 : 0] = 74; p[1] = 80; p[bg ? 0 : 2] = 20; p[3] = 85; } [t replaceRegion:MTLRegionMake2D(0, 0, 64, 64) mipmapLevel:0 withBytes:px bytesPerRow:256];
    CAMetalLayer *ly = [CAMetalLayer layer]; ly.opaque = YES; ly.frame = CGRectMake(0, 0, 64, 64); g_pcb = [q commandBuffer]; pe2_present_surface(ly, t, g_pcb, present_draw); [g_pcb commit]; [g_pcb waitUntilCompleted];
    for (int i = 0; i < 100 && !(ly.contents && CFGetTypeID((CFTypeRef)ly.contents) == IOSurfaceGetTypeID()); i++) [[NSRunLoop mainRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.01]];
    IOSurfaceRef s = (__bridge IOSurfaceRef)ly.contents; if (!s) { puts("nothing shown"); return 1; } IOSurfaceLock(s, 1, 0); uint8_t *p = (uint8_t *)IOSurfaceGetBaseAddress(s) + 5 * IOSurfaceGetBytesPerRow(s) + 20; int ok = near_(p[2], 74) && near_(p[1], 80) && near_(p[0], 20) && p[3] == 255; bad += !ok;
    printf("%s format %d: shown %d %d %d, opacity %d\n", ok ? "ok  " : "FAIL", (int)fs[k], p[2], p[1], p[0], p[3]); IOSurfaceUnlock(s, 1, 0); }
  return bad; } }''')
P
SDKROOT=$(xcrun --sdk macosx --show-sdk-path) clang -fno-objc-arc -w -o $O/p $O/p.m -framework Cocoa -framework QuartzCore -framework Metal -framework IOSurface && $O/p 2>/dev/null
