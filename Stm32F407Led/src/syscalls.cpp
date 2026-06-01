#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <functional>

static std::function<void(char)> _writeChar;

void Syscalls_setWriteFunction(std::function<void(char)> fn) {
    _writeChar = std::move(fn);
}

extern "C" {

register char* _stackPtr asm("sp");

caddr_t _sbrk(int incr) {
    extern char end asm("end");
    static char* heapEnd;
    if (heapEnd == nullptr) heapEnd = &end;
    char* prev = heapEnd;
    if (heapEnd + incr > _stackPtr) {
        errno = ENOMEM;
        return reinterpret_cast<caddr_t>(-1);
    }
    heapEnd += incr;
    return reinterpret_cast<caddr_t>(prev);
}

int _write(int, char* ptr, int len) {
    for (int i = 0; i < len; i++)
        if (_writeChar) _writeChar(ptr[i]);
    return len;
}

int _read(int, char*, int len)              { return len; }
int _close(int)                             { return -1; }
int _fstat(int, struct stat* st)            { st->st_mode = S_IFCHR; return 0; }
int _isatty(int)                            { return 1; }
int _lseek(int, int, int)                   { return 0; }
int _open(char*, int, ...)                  { return -1; }
int _getpid()                               { return 1; }
int _kill(int, int)                         { errno = EINVAL; return -1; }
void _exit(int status)                      { _kill(status, -1); while (true) {} }

} // extern "C"
