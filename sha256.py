#!/usr/bin/env python3
"""固件 SHA256 计算工具 — 复制结果到华为云上传页面的 SHA256 校验码"""
import hashlib
import sys
import os

def sha256_file(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        while True:
            data = f.read(65536)
            if not data:
                break
            h.update(data)
    return h.hexdigest()

if __name__ == '__main__':
    if len(sys.argv) < 2:
        print(f"Usage: python {sys.argv[0]} <firmware.bin>")
        print("  Computes SHA256 hex digest for Huawei Cloud OTA upload")
        sys.exit(1)

    path = sys.argv[1]
    if not os.path.isfile(path):
        print(f"ERROR: file not found: {path}")
        sys.exit(1)

    fsize = os.path.getsize(path)
    sha = sha256_file(path)

    print(f"File: {path}")
    print(f"Size: {fsize} bytes")
    print(f"SHA256: {sha}")
    print()
    print("Copy the SHA256 above into Huawei Cloud firmware upload page.")
