// mslcheck <file.metal>...: compiles Metal sources with the system's own compiler and lists those that fail
#import <Metal/Metal.h>
int main(int c, char **v) { @autoreleasepool { id<MTLDevice> d = MTLCreateSystemDefaultDevice(); __block int bad = 0; dispatch_queue_t q = dispatch_queue_create("p", DISPATCH_QUEUE_SERIAL);
    dispatch_apply(c - 1, DISPATCH_APPLY_AUTO, ^(size_t i) { @autoreleasepool { NSError *e = nil; id<MTLLibrary> l = [d newLibraryWithSource:[NSString stringWithContentsOfFile:@(v[i + 1]) encoding:4 error:nil] options:nil error:&e];
        BOOL ok = l && [l newFunctionWithName:l.functionNames.firstObject]; if (!ok) dispatch_sync(q, ^{ bad++; printf("FAIL %s: %.300s\n", v[i + 1], e.localizedDescription.UTF8String); }); } });
    printf("%d compiled, %d failed\n", c - 1 - bad, bad); return bad != 0; } }
