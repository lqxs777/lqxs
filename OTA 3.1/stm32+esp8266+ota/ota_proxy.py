#!/usr/bin/env python3
"""
OTA HTTPS 代理：ESP8266 HTTP/1.1 → PC → HTTPS OBS
ESP8266 连 PC:8080，发送标准 HTTP 请求（带 Host 头），代理转 HTTPS
"""
from http.server import HTTPServer, BaseHTTPRequestHandler
import urllib.request
import ssl

PROXY_PORT = 8080

class ProxyHandler(BaseHTTPRequestHandler):
    def do_GET(self):
        host = self.headers.get('Host', '')
        if not host:
            self.send_error(400, "Missing Host header")
            return

        target = f"https://{host}{self.path}"
        print(f"\n[->] {target}")

        try:
            ctx = ssl.create_default_context()
            ctx.check_hostname = False
            ctx.verify_mode = ssl.CERT_NONE

            req = urllib.request.Request(target)
            # 转发原始请求头（去掉 Host，urllib 会自动加）
            for k, v in self.headers.items():
                if k.lower() != 'host':
                    req.add_header(k, v)

            with urllib.request.urlopen(req, context=ctx, timeout=60) as resp:
                data = resp.read()
                self.send_response(resp.status)
                self.send_header('Content-Length', str(len(data)))
                self.end_headers()
                self.wfile.write(data)
                print(f"[<-] {resp.status} {len(data)} bytes OK")

        except urllib.error.HTTPError as e:
            body = e.read()
            print(f"[<-] HTTP {e.code}")
            print(f"     Body: {body.decode('utf-8', errors='replace')[:500]}")
            self.send_response(e.code)
            self.send_header('Content-Length', str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        except Exception as e:
            print(f"[ERR] {e}")
            self.send_response(502)
            self.end_headers()
            self.wfile.write(str(e).encode())

    def log_message(self, format, *args):
        pass

if __name__ == '__main__':
    print(f"OTA Proxy listening on http://0.0.0.0:{PROXY_PORT}")
    HTTPServer(('0.0.0.0', PROXY_PORT), ProxyHandler).serve_forever()
