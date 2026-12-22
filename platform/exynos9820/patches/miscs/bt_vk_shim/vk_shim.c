typedef long ssize_t;
typedef unsigned long size_t;
typedef unsigned int uid_t;
typedef unsigned int mode_t;

extern uid_t getuid(void);
extern int open(const char *pathname, int flags, ...);
extern ssize_t read(int fd, void *buf, size_t count);
extern ssize_t write(int fd, const void *buf, size_t count);
extern int fsync(int fd);
extern int close(int fd);
extern void *dlsym(void *handle, const char *symbol);
extern int __android_log_print(int prio, const char *tag, const char *fmt, ...);

#define RTLD_NEXT ((void *)-1)
#define O_RDONLY 0
#define O_WRONLY 1
#define O_CREAT  0100
#define O_TRUNC  01000
#define ANDROID_LOG_INFO 4
#define ANDROID_LOG_WARN 5
#define AID_BLUETOOTH 1002
#define BT_VK_KEY_PATH "/data/misc/bluedroid/.bt_vk_key"

typedef int (*vk_read_fn)(void *self, int type, char *out, int *out_len);
typedef int (*vk_write_fn)(void *self, int type, char *in, int in_len);

int _ZN18VaultKeeperManager4readEiPcPi(void *self, int type, char *out, int *out_len) {
    if (getuid() == AID_BLUETOOTH && type == 2) {
        if (!out || !out_len) return -1;
        int fd = open(BT_VK_KEY_PATH, O_RDONLY);
        if (fd < 0) {
            __android_log_print(ANDROID_LOG_INFO, "BT_VK_SHIM", "No persisted BT key yet at %s", BT_VK_KEY_PATH);
            *out_len = 0;
            return -1;
        }
        ssize_t n = read(fd, out, 64);
        close(fd);
        if (n <= 0) {
            *out_len = 0;
            return -1;
        }
        *out_len = (int)n;
        __android_log_print(ANDROID_LOG_INFO, "BT_VK_SHIM", "Read persisted BT key (%d bytes)", *out_len);
        return 0;
    }
    vk_read_fn real_read = (vk_read_fn)dlsym(RTLD_NEXT, "_ZN18VaultKeeperManager4readEiPcPi");
    if (!real_read) return -1;
    return real_read(self, type, out, out_len);
}

int _ZN18VaultKeeperManager5writeEiPci(void *self, int type, char *in, int in_len) {
    if (getuid() == AID_BLUETOOTH && type == 2) {
        if (!in || in_len <= 0 || in_len > 4096) return -1;
        int fd = open(BT_VK_KEY_PATH, O_WRONLY | O_CREAT | O_TRUNC, (mode_t)0600);
        if (fd < 0) {
            __android_log_print(ANDROID_LOG_WARN, "BT_VK_SHIM", "Failed to open %s for write", BT_VK_KEY_PATH);
            return -1;
        }
        ssize_t n = write(fd, in, (size_t)in_len);
        fsync(fd);
        close(fd);
        if (n != in_len) return -1;
        __android_log_print(ANDROID_LOG_INFO, "BT_VK_SHIM", "Persisted BT key (%d bytes)", in_len);
        return 0;
    }
    vk_write_fn real_write = (vk_write_fn)dlsym(RTLD_NEXT, "_ZN18VaultKeeperManager5writeEiPci");
    if (!real_write) return -1;
    return real_write(self, type, in, in_len);
}
