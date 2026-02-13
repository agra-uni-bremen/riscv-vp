/*#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <stddef.h>

extern void putchar(char c); // implement UART output

// Minimal write: outputs to UART
int _write(int fd, const void *buf, size_t count) {
    const char *cbuf = (const char *)buf;
    for (size_t i = 0; i < count; i++) {
        putchar(cbuf[i]);
    }
    return count;
}

// Minimal read: not implemented
int _read(int fd, void *buf, size_t count) {
    errno = ENOSYS;
    return -1;
}

// File control stubs
int _close(int fd) { return -1; }
int _fstat(int fd, struct stat *st) { return 0; }
int _isatty(int fd) { return 1; }
off_t _lseek(int fd, off_t offset, int whence) { return 0; }

// Minimal process stubs
int _getpid(void) { return 1; }
int _kill(int pid, int sig) { return 0; }

// Minimal heap for malloc
static char heap[1024];
static char *heap_end = heap;
void *_sbrk(ptrdiff_t incr) {
    char *prev = heap_end;
    heap_end += incr;
    return (void*)prev;
}

// Exit stub
void _exit(int status) {
    while (1) {} // hang
}
*/