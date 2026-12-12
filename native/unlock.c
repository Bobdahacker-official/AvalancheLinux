#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

static void wipe(void *buffer, size_t size)
{
    volatile unsigned char *byte = buffer;
    while (size-- > 0)
        *byte++ = 0;
}

static int prompt(int tty, unsigned char *secret, size_t capacity)
{
    struct termios original;
    if (tcgetattr(tty, &original) < 0)
        return -1;

    struct termios hidden = original;
    hidden.c_lflag |= ICANON;
    hidden.c_lflag &= (tcflag_t)~(ECHO | ECHONL | ISIG | IEXTEN);
    hidden.c_iflag &= (tcflag_t)~(IXON | IXOFF | ISTRIP);
    hidden.c_cc[VEOF] = _POSIX_VDISABLE;
    hidden.c_cc[VERASE] = 127;
    hidden.c_cc[VKILL] = 21;
    if (tcsetattr(tty, TCSAFLUSH, &hidden) < 0)
        return -1;

    ssize_t used = -1;
    if (dprintf(tty, "Unlock Avalanche system\r\nDisk passphrase: ") >= 0) {
        do {
            used = read(tty, secret, capacity);
        } while (used < 0 && errno == EINTR);
    }
    int restored = tcsetattr(tty, TCSAFLUSH, &original);
    (void)dprintf(tty, "\r\n");
    if (restored < 0 || used <= 1 || secret[used - 1] != '\n')
        return -1;
    for (ssize_t i = 0; i < used - 1; i++)
        if (secret[i] < 32 || secret[i] > 126)
            return -1;
    return (int)(used - 1);
}

static int unlock(int tty, const char *device)
{
    unsigned char secret[129] = {0};
    int length = prompt(tty, secret, sizeof secret);
    if (length < 0) {
        wipe(secret, sizeof secret);
        return 1;
    }

    int fd[2];
    if (pipe(fd) < 0) {
        wipe(secret, sizeof secret);
        return -1;
    }

    pid_t child = fork();
    if (child == 0) {
        wipe(secret, sizeof secret);
        close(fd[1]);
        if (dup2(fd[0], STDIN_FILENO) < 0 ||
            dup2(tty, STDOUT_FILENO) < 0 ||
            dup2(tty, STDERR_FILENO) < 0)
            _exit(125);
        close(fd[0]);
        execl("/sbin/cryptsetup", "cryptsetup", "open", "--type", "luks2",
              "--key-file", "-", device, "ridge-system", (char *)NULL);
        _exit(125);
    }
    close(fd[0]);
    ssize_t written = -1;
    if (child > 0) {
        do {
            written = write(fd[1], secret, (size_t)length);
        } while (written < 0 && errno == EINTR);
    }
    wipe(secret, sizeof secret);
    close(fd[1]);
    if (child < 0)
        return -1;

    int status;
    pid_t exited;
    do {
        exited = waitpid(child, &status, 0);
    } while (exited < 0 && errno == EINTR);
    if (exited < 0 || written != length || !WIFEXITED(status))
        return -1;
    return WEXITSTATUS(status) == 2 ? 1 : (WEXITSTATUS(status) == 0 ? 0 : -1);
}

int main(int argc, char **argv)
{
    if (argc != 3 || strncmp(argv[1], "/dev/", 5) != 0 ||
        (strcmp(argv[2], "/dev/tty1") != 0 && strcmp(argv[2], "/dev/ttyS0") != 0))
        return 2;
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR)
        return 2;

    int tty = open(argv[2], O_RDWR | O_CLOEXEC | O_NOCTTY);
    if (tty < 0) {
        perror(argv[2]);
        return 2;
    }
    for (int attempt = 0; attempt < 3; attempt++) {
        int result = unlock(tty, argv[1]);
        if (result <= 0) {
            close(tty);
            return result == 0 ? 0 : 2;
        }
        (void)dprintf(tty, "Unable to unlock with that passphrase.\r\n");
    }
    close(tty);
    return 1;
}
