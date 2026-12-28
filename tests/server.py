# A web server on this Mac only, for tests/winapi.c: http on 18471, https with a certificate nobody trusts on 18472.
import sys, ssl, time, threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
class H(BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'
    def log_message(self, *a): pass
    def out(self, s, b, *h):
        self.send_response(s); [self.send_header(*x) for x in h]; self.send_header('Content-Length', str(len(b))); self.end_headers(); self.wfile.write(b)
    def do_GET(self):
        if self.path == '/moved': return self.out(302, b'moved', ('Location', '/hello'))
        if self.path == '/slow': time.sleep(3)
        if self.path == '/big': return self.out(200, bytes(i * 7 & 255 for i in range(256)) * 65536)
        if self.path == '/gone': return self.out(404, b'no such page')
        self.out(200, b'hello ' + self.path.encode(), ('X-Two', 'a'), ('X-Two', 'b'), ('Content-Type', 'text/plain'))
    def do_POST(self):
        n = int(self.headers.get('Content-Length') or 0); b = self.rfile.read(n)
        self.out(201, ('%s|%s|%s|%s' % (self.command, self.headers.get('X-Mine'), self.headers.get('User-Agent'), b.decode())).encode())
    do_PUT = do_POST
a = ThreadingHTTPServer(('127.0.0.1', 18471), H); b = ThreadingHTTPServer(('127.0.0.1', 18472), H)
c = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER); c.load_cert_chain(sys.argv[1], sys.argv[2]); b.socket = c.wrap_socket(b.socket, server_side=True)
threading.Thread(target=a.serve_forever, daemon=True).start(); b.serve_forever()
