"""Host-/Origin-Pruefung mit dem ECHTEN Sketch-Code (rbHostIsIp, rbOriginOk): nur IPv4-Host (mit oder ohne Port),
fremder oder leerer Host mit Origin, Hostnamen (DNS-Rebinding) und falsche Origin-Koepfe werden abgewiesen;
Anfragen ohne Origin (Kurzbefehle, curl) und die eigene Seite laufen durch. Dazu: beide Routenwrapper rufen die Pruefung.
Aufruf: python tests/host_origin_0804.py"""
from pathlib import Path
import subprocess, sys, tempfile, re
ROOT = Path(__file__).resolve().parents[1]
ino = (next((ROOT / 'firmware').glob('RavestickBoard_v*'))).parent
fw = max((ROOT / 'firmware').glob('RavestickBoard_v*'), key=lambda p: tuple(int(x) for x in re.findall(r'\d+', p.name)))
src = next(fw.glob('*.ino')).read_text(encoding='utf8')
a = src.index('static bool rbHostIsIp(const String &h) {'); b = src.index('void respond(bool ok, const String &message, int status);', a)
part = src[a:b]
stub = r'''
#include <string>
#include <cassert>
#include <iostream>
class String { public: std::string s; String(){} String(const char*c):s(c?c:""){} String(const std::string&x):s(x){}
  size_t length() const {return s.size();} char operator[](size_t i) const {return s[i];}
  int indexOf(char c) const {auto p=s.find(c);return p==std::string::npos?-1:(int)p;}
  String substring(size_t f) const {return String(s.substr(f));} String substring(size_t f,size_t t) const {return String(s.substr(f,t-f));}
  bool equals(const String&o) const {return s==o.s;} String operator+(const String&o) const {return String(s+o.s);} };
'''
main = r'''
int main(){
 // eigene Seite und Werkzeuge
 assert(rbOriginOk("192.168.4.1","http://192.168.4.1"));
 assert(rbOriginOk("192.168.4.1","")); assert(rbOriginOk("192.168.4.1:80","http://192.168.4.1:80"));
 assert(rbOriginOk("","")); assert(rbOriginOk("10.0.0.5","")); // ohne Host (HTTP/1.0) und ohne Origin
 // DNS-Rebinding / Hostnamen
 assert(!rbOriginOk("evil.example","")); assert(!rbOriginOk("localhost","")); assert(!rbOriginOk("rb.test","http://rb.test"));
 assert(!rbOriginOk("192.168.4.1.evil.example","")); assert(!rbOriginOk("192.168.4","")); assert(!rbOriginOk("192.168.4.1.5","")); assert(!rbOriginOk("1234.1.1.1",""));
 assert(!rbOriginOk("192.168.4.1:","")); assert(!rbOriginOk("192.168.4.1:80a","")); assert(!rbOriginOk("192.168.4.1:123456","")); assert(!rbOriginOk("..1.1",""));
 assert(!rbOriginOk("[::1]",""));
 // fremde Seite im Browser
 assert(!rbOriginOk("192.168.4.1","http://evil.example")); assert(!rbOriginOk("192.168.4.1","null"));
 assert(!rbOriginOk("192.168.4.1","https://192.168.4.1")); assert(!rbOriginOk("192.168.4.1","http://192.168.4.2"));
 assert(!rbOriginOk("","http://192.168.4.1"));
 std::cout<<"OK"<<std::endl; return 0; }
'''
with tempfile.TemporaryDirectory() as d:
    c = Path(d) / 't.cpp'; c.write_text(stub + part + main, encoding='utf8')
    r = subprocess.run(['g++', '-std=c++17', '-Wall', '-Werror', str(c), '-o', str(Path(d) / 't')], capture_output=True, text=True)
    if r.returncode: print(r.stdout, r.stderr); print('FAILS: 1'); sys.exit(1)
    r = subprocess.run([str(Path(d) / 't')], capture_output=True, text=True)
    print(r.stdout.strip(), r.stderr.strip()[-300:])
    ok = r.returncode == 0 and 'OK' in r.stdout
fails = 0 if ok else 1
# beide Wrapper pruefen, Diagnose zaehlt mit, Origin-Kopf wird gesammelt
checks = [('httpOriginCheck()' in src[src.index('static void httpRoute('):src.index('static void httpRoute(') + 400], 'httpRoute ruft die Pruefung'),
          ('!httpOriginCheck()' in src[src.index('static void httpRouteGuarded('):src.index('static void httpRouteGuarded(') + 600], 'httpRouteGuarded ruft die Pruefung'),
          ('{"If-None-Match", "Origin"}' in src and 'collectHeaders(requestHeaders, 2)' in src, 'Origin-Kopf wird gesammelt'),
          ('abgewiesen (403)' in src, 'Diagnose nennt abgewiesene Anfragen')]
for ok2, msg in checks:
    if not ok2: print('FAIL', msg); fails += 1
print('FAILS:', fails); sys.exit(1 if fails else 0)
