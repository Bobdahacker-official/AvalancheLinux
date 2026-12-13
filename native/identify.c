#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

static int matches(int fd, off_t pos, const char *magic, size_t length)
{
    unsigned char data[32];
    return length <= sizeof data && pos >= 0 &&
        pread(fd, data, length, pos) == (ssize_t)length && !memcmp(data, magic, length);
}

#define HAS(pos, sig) matches(fd, (pos), (sig), sizeof(sig)-1)

static const char *classify(int fd, const char *ext, off_t size)
{
    if (HAS(0, "MZ")) {
        unsigned char offset[4];
        if (pread(fd, offset, sizeof offset, 60) == 4) {
            uint32_t pos = offset[0] | (uint32_t)offset[1]<<8 |
                (uint32_t)offset[2]<<16 | (uint32_t)offset[3]<<24;
            if (HAS(pos,"PE\0\0") || HAS(pos,"NE")) return "windows";
        }
        return "dos";
    }
    if (HAS(0, "\xd0\xcf\x11\xe0\xa1\xb1\x1a\xe1") && !strcasecmp(ext,".msi"))
        return "msi";
    if (HAS(0,"!<arch>\ndebian-binary")) return "deb";
    if (HAS(0,"\xed\xab\xee\xdb")) return "rpm";
    if (HAS(0,"\x7f" "ELF") && (HAS(8,"AI\x02") || HAS(8,"AI\x01"))) return "appimage";
    if (HAS(0,"PK\003\004") && !strcasecmp(ext,".apk")) return "android";
    if (HAS(0,"\xcf\xfa\xed\xfe") || HAS(0,"\xce\xfa\xed\xfe") ||
        (HAS(0,"\xca\xfe\xba\xbe") && HAS(4,"\0\0"))) return "mach";
    if (HAS(size-512,"koly")) return "dmg";
    if (HAS(32769,"CD001") || HAS(32769,"BEA01")) return "iso";
    if (HAS(0,"[Flatpak Ref]")) return "flatpakref";
    if (!strcasecmp(ext,".flatpak") && size>64) return "flatpak";
    if (!strcasecmp(ext,".com") && size>0 && size<=65536) return "dos";
    return NULL;
}

int main(int argc, char **argv)
{
    if (argc!=2) return 2;
    const char *ext=strrchr(argv[1],'.');
    int fd=open(argv[1],O_CLOEXEC|O_NOFOLLOW|O_RDONLY|O_NONBLOCK);
    if (fd<0) { perror(argv[1]); return 1; }
    struct stat st;
    const char *kind=NULL;
    if (fstat(fd,&st)==0 && S_ISREG(st.st_mode))
        kind=classify(fd,ext?ext:"",st.st_size);
    close(fd);
    if (!kind) return 1;
    puts(kind);
    return 0;
}
