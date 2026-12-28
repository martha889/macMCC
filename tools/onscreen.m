// onscreen <pid> <seconds>: says when windows of that process appear on or leave the screen, and when it stops being the front app
#import <Cocoa/Cocoa.h>
int main(int c, char **v) { @autoreleasepool { int pid = atoi(v[1]); double t0 = CFAbsoluteTimeGetCurrent(), t = 0; int w0 = -1, f0 = -1; while ((t = CFAbsoluteTimeGetCurrent() - t0) < atof(v[2])) { @autoreleasepool {
  CFArrayRef a = CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly, 0); int n = 0; for (NSDictionary *d in (__bridge NSArray *)a) if ([d[(id)kCGWindowOwnerPID] intValue] == pid) n++; CFRelease(a);
  [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.02]]; int f = NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier == pid;
  if (n != w0 || f != f0) printf("%.2f s: %d windows on screen, %s\n", t, n, f ? "in front" : "not in front"); w0 = n; f0 = f; if (kill(pid, 0)) { printf("%.2f s: gone\n", t); break; } } } } return 0; }
