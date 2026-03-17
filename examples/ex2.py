import sys
import time

start = time.monotonic()

data = sys.stdin.buffer.read()
n, _, rest = data.partition(b'\n')
s = 0
for line in rest.split(b'\n'):
    if line:
        s ^= int(line)
print(s)

elapsed = time.monotonic() - start
print(f"ex2.py: {elapsed * 1000:.0f} ms", file=sys.stderr)
