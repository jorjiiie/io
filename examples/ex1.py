import sys
import time

start = time.monotonic()

n = int(input())
s = 0
for _ in range(n):
    s ^= int(input())
print(s)

elapsed = time.monotonic() - start
print(f"ex1: {elapsed * 1000:.0f} ms", file=sys.stderr)
