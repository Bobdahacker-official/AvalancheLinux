#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <ftw.h>
#include <linux/fs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <poll.h>
#include <time.h>

static int watcher;
static int visit(const char *path, const struct stat *st, int type, struct FTW *info)
{
    (void)st;
    if (info->level && path[info->base] == '.')
        return type == FTW_D ? FTW_SKIP_SUBTREE : FTW_CONTINUE;
    if (type == FTW_D && inotify_add_watch(watcher, path, IN_ONLYDIR | IN_DONT_FOLLOW |
            IN_CLOSE_WRITE | IN_MOVED_TO | IN_CREATE | IN_MOVE_SELF | IN_DELETE_SELF) < 0)
        return FTW_SKIP_SUBTREE;
    return FTW_CONTINUE;
}

static long long millis(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

/* Rebuild watches after bursts, including moves and queue overflow. Periodic
 * reconciliation covers changes during watch replacement and watch limits. */
static int watch(int count, char **paths)
{
    for (;;) {
        watcher = inotify_init1(IN_CLOEXEC | IN_NONBLOCK);
        if (watcher < 0) return -1;
        for (int i = 0; i < count; i++)
            nftw(paths[i], visit, 16, FTW_PHYS | FTW_MOUNT | FTW_ACTIONRETVAL);
        if (puts("scan") == EOF || fflush(stdout)) return -1;
        struct pollfd event = {watcher, POLLIN, 0};
        long long deadline = millis() + 300000, limit = 0;
        for (;;) {
            long long left = deadline - millis();
            if (left <= 0) break;
            int result = poll(&event, 1, (int)left);
            if (result < 0 && errno == EINTR) continue;
            if (result < 0) return -1;
            if (!result) break;
            char batch[65536];
            if (read(watcher, batch, sizeof batch) < 0 && errno != EINTR) return -1;
            long long now = millis();
            if (!limit) limit = now + 15000;
            deadline = now + 1500 < limit ? now + 1500 : limit;
        }
        close(watcher);
    }
}

static int transfer(int src, int dst, off_t size)
{
    if (!ioctl(dst, FICLONE, src)) return 0;
    char buf[131072];
    while (size > 0) {
        ssize_t n = read(src, buf, size > (off_t)sizeof buf ? sizeof buf : (size_t)size);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) { if (!n) errno = EIO; return -1; }
        for (ssize_t pos = 0; pos < n;) {
            ssize_t out = write(dst, buf + pos, (size_t)(n - pos));
            if (out < 0 && errno == EINTR) continue;
            if (out <= 0) return -1;
            pos += out;
        }
        size -= n;
    }
    return 0;
}

static int copy(const char *from, const char *to)
{
    struct stat a, b;
    int src = open(from, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (src < 0 || fstat(src, &a)) return -1;
    if (!S_ISREG(a.st_mode) || a.st_size > 128 * 1024 * 1024) {
        errno = EINVAL;
        return -1;
    }
    char *temp;
    if (asprintf(&temp, "%s.partial.XXXXXX", to) < 0) return -1;
    int dst = mkstemp(temp);
    if (dst < 0) return -1;
    int result = transfer(src, dst, a.st_size);
    if (!result) result = fstat(src, &b);
    if (!result && (a.st_size != b.st_size || a.st_ctim.tv_sec != b.st_ctim.tv_sec ||
                    a.st_ctim.tv_nsec != b.st_ctim.tv_nsec)) {
        errno = EAGAIN;
        result = -1;
    }
    if (!result) result = fsync(dst);
    if (close(dst)) result = -1;
    if (!result) result = renameat2(AT_FDCWD, temp, AT_FDCWD, to, RENAME_NOREPLACE);
    int saved = errno;
    if (result) unlink(temp);
    free(temp);
    close(src);
    errno = saved;
    return result;
}

int main(int argc, char **argv)
{
    if (argc >= 3 && !strcmp(argv[1], "watch")) {
        if (!watch(argc - 2, argv + 2)) return 0;
    } else if (argc == 4 && !strcmp(argv[1], "copy")) {
        if (!copy(argv[2], argv[3])) return 0;
    } else {
        fputs("usage: ridge-history watch DIR... | copy SOURCE NEWFILE\n", stderr);
        return 2;
    }
    perror("ridge-history");
    return 1;
}
