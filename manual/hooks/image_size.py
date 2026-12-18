"""Show each screenshot at 2/3 of its pixel width: the shots are taken at 150% display scaling,
and this keeps a small dialog at its real size instead of filling the text column.
Images that already have a width are left alone."""
import os
import re
import struct

SCALE = 2 / 3
IMG = re.compile(r'<img\b[^>]*>')
SRC = re.compile(r'\bsrc="([^"]+)"')


def image_width(path):
    with open(path, 'rb') as f:
        head = f.read(26)
    if head[:8] == b'\x89PNG\r\n\x1a\n':
        return struct.unpack('>I', head[16:20])[0]
    if head[:6] in (b'GIF87a', b'GIF89a'):
        return struct.unpack('<H', head[6:8])[0]
    return None


def on_page_content(html, page, config, files):
    docs = config['docs_dir']

    def fix(m):
        tag = m.group(0)
        if 'width=' in tag:
            return tag
        src = SRC.search(tag)
        if not src or 'assets/' not in src.group(1):
            return tag
        path = os.path.join(docs, 'assets', src.group(1).split('assets/', 1)[1])
        if not os.path.isfile(path):
            return tag
        w = image_width(path)
        if not w:
            return tag
        return tag[:-1].rstrip('/').rstrip() + ' width="%d">' % round(w * SCALE)

    return IMG.sub(fix, html)
