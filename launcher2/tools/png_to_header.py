"""Turns a PNG into a C++ header for TRG Launcher 2.0's logo (ProjectConfig::logo_png).

    python png_to_header.py logo.png logo_png.h kMyLogoPng

Then in project.cpp:  p.logo_png = kMyLogoPng;  p.logo_png_size = sizeof kMyLogoPng;

The pixels are stored uncompressed (deflate level 0) so the header is bigger but the program is not: compressed data
inside an exe looks packed or encrypted, and machine learning antivirus scores count that against it. The zip the
program ships in compresses it anyway.
"""
import struct
import sys
import zlib


def stored_png(data):
    """The same PNG with its image data re-deflated at level 0 (and nothing else changed)."""
    chunks, idat, at = [], b'', 8
    while at < len(data):
        length, kind = struct.unpack('>I4s', data[at:at + 8])
        body = data[at + 8:at + 8 + length]
        at += 12 + length
        if kind == b'IDAT':
            if not idat:
                chunks.append((b'IDAT', None))
            idat += body
        else:
            chunks.append((kind, body))
    raw = zlib.decompress(idat)
    out = [data[:8]]
    for kind, body in chunks:
        if body is None:
            body = zlib.compress(raw, 0)
        out.append(struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body) & 0xffffffff))
    return b''.join(out)


def main():
    if len(sys.argv) != 4:
        print(__doc__)
        return 1
    src, out, name = sys.argv[1:]
    data = open(src, 'rb').read()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        print(src + ' is not a PNG')
        return 1
    data = stored_png(data)
    lines = ['// ' + src.replace('\\', '/').split('/')[-1] + ', as an uncompressed PNG (made with launcher2/tools/png_to_header.py). Generated.',
             '#pragma once', '', 'inline constexpr unsigned char %s[%d] = {' % (name, len(data))]
    for i in range(0, len(data), 24):
        lines.append('    ' + ','.join('0x%02X' % b for b in data[i:i + 24]) + ',')
    lines.append('};')
    open(out, 'w', newline='\n').write('\n'.join(lines) + '\n')
    print('%s: %d bytes' % (out, len(data)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
