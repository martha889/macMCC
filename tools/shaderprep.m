// shaderprep find <out folder> <known folder> <game file>...: takes the Direct3D 11 shaders out of the game's files, named as the app names them
// shaderprep compile <folder>: has macOS compile every .metal file there; it keeps the results, so the game later gets them at once
#import <Metal/Metal.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
static uint32_t u32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint64_t fnv(const uint8_t *p, uint64_t n) { uint64_t h = 0xcbf29ce484222325ull; while (n--) { h ^= *p++; h *= 0x100000001b3ull; } return h; }   // as in w64/d3d11.m
static const char *kind(const uint8_t *b, uint32_t n) { uint32_t k = u32(b + 28); if (!k || k > 32 || 32 + 4 * k > n) return 0;
    for (uint32_t i = 0; i < k; i++) { uint32_t o = u32(b + 32 + 4 * i); if (o > n - 12 || o < 32) return 0; if (!memcmp(b + o, "SHDR", 4) || !memcmp(b + o, "SHEX", 4)) { uint32_t t = u32(b + o + 8) >> 16; static const char *N[] = {"ps", "vs", "gs", "hs", "ds", "cs"}; return t < 6 ? N[t] : 0; } } return 0; }
int main(int c, char **v) { @autoreleasepool {
    if (c >= 5 && !strcmp(v[1], "find")) { NSMutableSet *seen = [NSMutableSet set]; NSLock *l = [NSLock new]; __block int made = 0; const char *out = v[2], *known = v[3];
        dispatch_apply(c - 4, dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^(size_t f) { @autoreleasepool {
            int fd = open(v[f + 4], O_RDONLY); struct stat st; if (fd < 0) return; if (fstat(fd, &st) || st.st_size < 64) { close(fd); return; } size_t z = st.st_size; const uint8_t *b = mmap(0, z, PROT_READ, MAP_PRIVATE, fd, 0); close(fd); if (b == MAP_FAILED) return;
            for (const uint8_t *p = b, *e = b + z; (p = memmem(p, e - p, "DXBC", 4)); p += 4) { if (e - p < 40) break; uint32_t n = u32(p + 24); if (u32(p + 20) != 1 || n < 64 || n > 4 << 20 || n > e - p) continue; const char *k = kind(p, n); if (!k) continue;
                char nm[40], t[1200]; snprintf(nm, 40, "%s_%016llx", k, fnv(p, n)); NSString *s = @(nm); [l lock]; int old = [seen containsObject:s]; if (!old) [seen addObject:s]; [l unlock]; if (old) continue;
                snprintf(t, sizeof t, "%s/%s.json", known, nm); if (!access(t, F_OK)) continue; snprintf(t, sizeof t, "%s/%s.dxbc", out, nm); FILE *o = fopen(t, "wb"); if (!o || fwrite(p, 1, n, o) != n) { perror(t); exit(1); } fclose(o); [l lock]; made++; [l unlock]; }
            munmap((void *)b, z); } });
        printf("%lu shaders in the files, %d of them new\n", (unsigned long)seen.count, made); return 0; }
    if (c == 3 && !strcmp(v[1], "compile")) { id<MTLDevice> d = MTLCreateSystemDefaultDevice(); NSString *dir = @(v[2]); NSMutableArray *a = [NSMutableArray array]; for (NSString *f in [[NSFileManager defaultManager] contentsOfDirectoryAtPath:dir error:nil]) if ([f hasSuffix:@".metal"]) [a addObject:f];
        MTLCompileOptions *o = [MTLCompileOptions new]; o.fastMathEnabled = NO;   // the same options as the app's, or macOS would compile it again
        NSLock *l = [NSLock new]; __block int n = 0, bad = 0; double t0 = CFAbsoluteTimeGetCurrent(); int all = (int)a.count;
        dispatch_apply(all, dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^(size_t i) { @autoreleasepool { NSString *s = [NSString stringWithContentsOfFile:[dir stringByAppendingPathComponent:a[i]] encoding:NSUTF8StringEncoding error:nil]; NSError *e = nil; id<MTLLibrary> b = s ? [d newLibraryWithSource:s options:o error:&e] : nil;
            [l lock]; n++; if (!b && bad++ < 5) fprintf(stderr, "%s: %s\n", [a[i] UTF8String], e.localizedDescription.UTF8String ?: "unreadable"); if (n % 2000 == 0) { printf("  %d of %d, %.0f s\n", n, all, CFAbsoluteTimeGetCurrent() - t0); fflush(stdout); } [l unlock]; } });
        printf("%d shaders ready in %.1f s, %d failed\n", all - bad, CFAbsoluteTimeGetCurrent() - t0, bad); return 0; }
    fprintf(stderr, "usage: shaderprep find <out> <known> <file>... | compile <folder>\n"); return 2; } }
