#!/usr/bin/env python3
"""Taken from Dora: Journey to the Purple Planet. public.py <address/> <dist/web> [--insecure] : signed-out check of a deployed copy. Every file whole (streamed hash), gzip where expected, a range in the middle, a missing neighbour and an impossible range."""
import sys, os, hashlib, gzip, ssl, http.client, urllib.parse, re
U = urllib.parse.urlsplit(sys.argv[1]); R = sys.argv[2]; ctx = ssl._create_unverified_context() if '--insecure' in sys.argv else ssl.create_default_context(); bad = 0; n = 0; conn = None
def get(p, **h):
    global conn
    for again in (0, 1):
        try:
            conn = conn or (http.client.HTTPSConnection(U.hostname, U.port, context=ctx, timeout=60) if U.scheme == 'https' else http.client.HTTPConnection(U.hostname, U.port, timeout=60)); conn.request('GET', U.path + p, headers={'User-Agent': 'release-check', **{k.replace('_', '-'): v for k, v in h.items()}}); r = conn.getresponse(); return r
        except (http.client.HTTPException, OSError):
            conn = None
            if again: raise
def ok(c, *t):
    global bad, n; n += 1
    if not c: bad += 1; print('FAIL', *t)
def head(r, k): return [v for a, v in r.getheaders() if a.lower() == k]
def errors(r, code, name, total=None):
    b = r.read(); ok(r.status == code, name, 'status', r.status, 'expected', code); ok(head(r, 'cache-control') == ['no-store'], name, 'cache-control', head(r, 'cache-control')); ok(not head(r, 'expires'), name, 'expires')
    if head(r, 'content-encoding'): gzip.decompress(b)
    if total is not None: ok(head(r, 'content-range') == [f'bytes */{total}'], name, 'content-range', head(r, 'content-range'))
files = sorted(os.path.relpath(os.path.join(d, f), R) for d, _, fs in os.walk(R) for f in fs); kinds = set(); wire = 0
for f in files:
    want = open(os.path.join(R, f), 'rb').read(); q = urllib.parse.quote(f) if f != 'index.html' else ''; r = get(q, Accept_Encoding='identity'); h = hashlib.sha256(); size = 0
    while b := r.read(1 << 20): h.update(b); size += len(b)
    wire += size; ok(r.status == 200 and h.hexdigest() == hashlib.sha256(want).hexdigest(), f, 'differs', r.status, size); ok(not head(r, 'content-encoding'), f, 'identity is encoded'); cc = head(r, 'cache-control'); ok(cc == (['no-cache'] if f in ('index.html', 'favicon.ico') or f.startswith('assets/') else ['public, max-age=31536000, immutable']), f, 'cache-control', cc); ok(bool(head(r, 'etag')), f, 'no etag')
    ext = f.rsplit('.', 1)[-1]; mime = {'html': 'text/html', 'js': 'text/javascript', 'mjs': 'text/javascript', 'wasm': 'application/wasm', 'json': 'application/json', 'bin': 'application/octet-stream', 'webp': 'image/webp', 'png': 'image/png', 'jpg': 'image/jpeg', 'gz': 'application/octet-stream', 'webm': 'video/webm', 'css': 'text/css', 'svg': 'image/svg+xml'}.get(ext)
    if mime: ok((head(r, 'content-type') or [''])[0].startswith(mime), f, 'type', head(r, 'content-type'))
    if (ext, os.path.dirname(f)) in kinds: continue
    kinds.add((ext, os.path.dirname(f))); a, b = len(want) // 3, min(len(want) - 1, len(want) // 3 + 4999)
    for enc in ('identity', 'gzip'):
        r = get(q, Accept_Encoding=enc); body = r.read(); z = head(r, 'content-encoding') == ['gzip']; ok((gzip.decompress(body) if z else body) == want, f, enc, 'decoded differs')
        if enc == 'gzip' and ext in ('html', 'js', 'json', 'wasm', 'css', 'svg'): ok(z and any('accept-encoding' in v.lower() for v in head(r, 'vary')), f, 'no gzip or Vary'); print(f'{f}: {len(want)} -> {len(body)} bytes')
        whole = body; r = get(q, Accept_Encoding=enc, Range=f'bytes={a // 9}-{min(len(whole) - 1, a // 9 + 999)}'); part = r.read(); ok(r.status == 206 and part == whole[a // 9:a // 9 + 1000] and head(r, 'content-range') == [f'bytes {a // 9}-{min(len(whole) - 1, a // 9 + 999)}/{len(whole)}'], f, enc, 'range', r.status, head(r, 'content-range'))
        errors(get(q, Accept_Encoding=enc, Range=f'bytes={len(whole)}-'), 416, f + ' ' + enc, len(whole))
        if f != 'index.html': m = re.sub(r'(\w)(\.\w+)$', lambda k: ('0' if k[1] != '0' else '1') + k[2], f); m not in files and errors(get(urllib.parse.quote(m), Accept_Encoding=enc), 404, m + ' ' + enc)
print(len(files), 'files', wire, 'bytes', len(kinds), 'kinds;', n, 'checks,', bad, 'failed'); sys.exit(bool(bad))
