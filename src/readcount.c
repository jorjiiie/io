#include <stdio.h>
#include <unistd.h>

static size_t count = 0;
static size_t total_bytes = 0;

__attribute__((destructor)) static void fini(void) {
  fprintf(stderr, "read() calls: %zu, total bytes: %zu\n", count, total_bytes);
}

static void track(int fd, ssize_t ret) {
  if (fd == STDIN_FILENO && ret > 0) {
    count++;
    total_bytes += ret;
  }
}

ssize_t my_read(int fd, void *buf, size_t n) {
  ssize_t ret = read(fd, buf, n);
  track(fd, ret);
  return ret;
}

/* macOS stdio uses read$NOCANCEL internally */
extern ssize_t read$NOCANCEL(int, void *, size_t) __asm("_read$NOCANCEL");

ssize_t my_read_nocancel(int fd, void *buf, size_t n) {
  ssize_t ret = read$NOCANCEL(fd, buf, n);
  track(fd, ret);
  return ret;
}

#define INTERPOSE(replacement, original) \
  __attribute__((used, section("__DATA,__interpose"))) \
  static struct { void *r; void *o; } \
  interpose_##replacement = { (void *)replacement, (void *)original };

INTERPOSE(my_read, read)
INTERPOSE(my_read_nocancel, read$NOCANCEL)
