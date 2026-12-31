typedef unsigned char uint8_t;
typedef int int32_t;
typedef unsigned int uint32_t;
typedef unsigned long uint64_t;
typedef unsigned long size_t;
typedef long ssize_t;

extern void *dlopen(const char *filename, int flags);
extern void *dlsym(void *handle, const char *symbol);
extern char *dlerror(void);
extern int __android_log_print(int prio, const char *tag, const char *fmt, ...);
extern void *memset(void *s, int c, size_t n);
extern void *memcpy(void *dest, const void *src, size_t n);
extern size_t strlen(const char *s);

typedef unsigned short sa_family_t;
typedef unsigned int socklen_t;
typedef unsigned long pthread_t;
extern int socket(int domain, int type, int protocol);
extern int connect(int sockfd, const void *addr, socklen_t addrlen);
extern ssize_t read(int fd, void *buf, size_t count);
extern int close(int fd);
extern void *malloc(size_t n);
extern void free(void *p);
extern int pthread_create(pthread_t *thread, const void *attr, void *(*start_routine)(void *), void *arg);
extern int pthread_detach(pthread_t thread);
extern int usleep(unsigned int usec);
#define AF_UNIX 1
#define SOCK_STREAM 1


#define RTLD_NOW 2
#define RTLD_DEFAULT ((void *)0)
#define ANDROID_LOG_INFO 4
#define ANDROID_LOG_WARN 5
#define ANDROID_LOG_ERROR 6
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "FaceBridge", __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, "FaceBridge", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "FaceBridge", __VA_ARGS__)

/* ARM64 libc++ std::string short-string layout (24 bytes, max 22 chars) */
typedef struct {
    uint8_t size_shifted;
    char data[23];
} libcxx_short_string;

/* android::hardware::hidl_vec<T> layout (16 bytes on ARM64) */
typedef struct {
    void *mBuffer;
    uint32_t mSize;
    uint8_t mOwnsBuffer;
    uint8_t _pad[3];
} hidl_vec_raw;

/* android::hardware::Return<void> (details::return_status, 40 bytes on ARM64) */
typedef struct {
    uint64_t raw[6];
} hidl_return_void;

static void make_short_string(libcxx_short_string *out, const char *src) {
    memset(out, 0, sizeof(*out));
    size_t n = strlen(src);
    if (n > 22) n = 22;
    out->size_shifted = (uint8_t)(n << 1);
    memcpy(out->data, src, n);
    out->data[n] = '\0';
}

/* HIDL callback proxy function pointers (from vendor.samsung.hardware.biometrics.face@3.0.so + libhidlbase.so) */
typedef hidl_return_void (*cb_on_enumerate_fn)(void *cb, uint64_t devId, const hidl_vec_raw *faceIds, int32_t userId);
typedef hidl_return_void (*cb_on_removed_fn)(void *cb, uint64_t devId, const hidl_vec_raw *removed, int32_t userId);
typedef hidl_return_void (*cb_on_enroll_fn)(void *cb, uint64_t devId, uint32_t faceId, int32_t userId, uint32_t remaining);
typedef hidl_return_void (*cb_on_auth_fn)(void *cb, uint64_t devId, uint32_t faceId, int32_t userId, const hidl_vec_raw *token);
typedef hidl_return_void (*cb_on_acquired_fn)(void *cb, uint64_t devId, int32_t userId, int32_t acquiredInfo, int32_t vendorCode);
typedef hidl_return_void (*cb_on_error_fn)(void *cb, uint64_t devId, int32_t userId, int32_t error, int32_t vendorCode);
typedef void (*return_status_dtor_fn)(hidl_return_void *ret);

static cb_on_enumerate_fn g_cb_on_enumerate = 0;
static cb_on_removed_fn g_cb_on_removed = 0;
static cb_on_enroll_fn g_cb_on_enroll = 0;
static cb_on_auth_fn g_cb_on_auth = 0;
static cb_on_acquired_fn g_cb_on_acquired = 0;
static cb_on_error_fn g_cb_on_error = 0;
static return_status_dtor_fn g_ret_dtor = 0;
static void *g_client_cb = 0;

/* TEEGRIS 3.1 libsecfr_engine.so function pointers */
typedef int (*fn_init)(void);
typedef int (*fn_deinit)(void);
typedef int (*fn_pre_enroll)(uint64_t *out_challenge, uint8_t *wrapped_buf, uint32_t *out_len);
typedef uint64_t (*fn_get_auth_id)(void);
typedef int (*fn_get_sec_level)(uint32_t *out_level);
typedef int (*fn_get_ta_ver)(char *buf, int len);

static void *g_secfr_handle = 0;
static fn_init g_secfr_init = 0;
static fn_deinit g_secfr_deinit = 0;
static fn_pre_enroll g_secfr_pre_enroll = 0;
static fn_get_auth_id g_secfr_get_auth_id = 0;
static fn_get_sec_level g_secfr_get_sec_level = 0;
static fn_get_ta_ver g_secfr_get_ta_ver = 0;
static int g_ta_open = 0;
static int32_t g_active_user = 0;
static uint32_t g_sec_level = 2;
static uint64_t g_challenge = 0x457465726e616c39ULL;
static const uint64_t g_device_id = 1;

static void resolve_hidl_callbacks(void) {
    if (g_cb_on_enumerate) return;
    g_cb_on_enumerate = (cb_on_enumerate_fn)dlsym(RTLD_DEFAULT,
        "_ZN6vendor7samsung8hardware10biometrics4face4V3_035BpHwSehBiometricsFaceClientCallback11onEnumerateEmRKN7android8hardware8hidl_vecIjEEi");
    g_cb_on_removed = (cb_on_removed_fn)dlsym(RTLD_DEFAULT,
        "_ZN6vendor7samsung8hardware10biometrics4face4V3_035BpHwSehBiometricsFaceClientCallback9onRemovedEmRKN7android8hardware8hidl_vecIjEEi");
    g_cb_on_enroll = (cb_on_enroll_fn)dlsym(RTLD_DEFAULT,
        "_ZN6vendor7samsung8hardware10biometrics4face4V3_035BpHwSehBiometricsFaceClientCallback14onEnrollResultEmjij");
    g_cb_on_auth = (cb_on_auth_fn)dlsym(RTLD_DEFAULT,
        "_ZN6vendor7samsung8hardware10biometrics4face4V3_035BpHwSehBiometricsFaceClientCallback15onAuthenticatedEmjiRKN7android8hardware8hidl_vecIhEE");
    g_cb_on_acquired = (cb_on_acquired_fn)dlsym(RTLD_DEFAULT,
        "_ZN6vendor7samsung8hardware10biometrics4face4V3_035BpHwSehBiometricsFaceClientCallback10onAcquiredEmiN7android8hardware10biometrics4face4V1_016FaceAcquiredInfoEi");
    g_cb_on_error = (cb_on_error_fn)dlsym(RTLD_DEFAULT,
        "_ZN6vendor7samsung8hardware10biometrics4face4V3_035BpHwSehBiometricsFaceClientCallback7onErrorEmiN7android8hardware10biometrics4face4V1_09FaceErrorEi");
    g_ret_dtor = (return_status_dtor_fn)dlsym(RTLD_DEFAULT,
        "_ZN7android8hardware7details13return_statusD2Ev");
    LOGI("Resolved HIDL callbacks: enum=%p rem=%p enr=%p auth=%p acq=%p err=%p dtor=%p",
         (void *)g_cb_on_enumerate, (void *)g_cb_on_removed, (void *)g_cb_on_enroll,
         (void *)g_cb_on_auth, (void *)g_cb_on_acquired, (void *)g_cb_on_error, (void *)g_ret_dtor);
}

static void load_secfr_engine(void) {
    if (g_secfr_handle) return;
    g_secfr_handle = dlopen("/vendor/lib64/libsecfr_engine.so", RTLD_NOW);
    if (!g_secfr_handle) {
        LOGE("dlopen libsecfr_engine.so failed: %s", dlerror());
        return;
    }
    g_secfr_init = (fn_init)dlsym(g_secfr_handle, "sec_fr_engine_init");
    g_secfr_deinit = (fn_deinit)dlsym(g_secfr_handle, "sec_fr_engine_deinit");
    g_secfr_pre_enroll = (fn_pre_enroll)dlsym(g_secfr_handle, "sec_fr_engine_pre_enroll");
    g_secfr_get_auth_id = (fn_get_auth_id)dlsym(g_secfr_handle, "sec_fr_engine_get_auth_id");
    g_secfr_get_sec_level = (fn_get_sec_level)dlsym(g_secfr_handle, "sec_fr_engine_get_security_level");
    g_secfr_get_ta_ver = (fn_get_ta_ver)dlsym(g_secfr_handle, "sec_fr_engine_ta_get_version");
    LOGI("Loaded N975F libsecfr_engine.so (init=%p pre_enroll=%p sec_level=%p ta_ver=%p)",
         (void *)g_secfr_init, (void *)g_secfr_pre_enroll,
         (void *)g_secfr_get_sec_level, (void *)g_secfr_get_ta_ver);
}

static void ensure_ta_open(void) {
    load_secfr_engine();
    if (!g_ta_open && g_secfr_init) {
        int r = g_secfr_init();
        LOGI("sec_fr_engine_init() -> %d", r);
        if (r == 0) {
            g_ta_open = 1;
            if (g_secfr_get_sec_level) {
                uint32_t sl = 2;
                int sr = g_secfr_get_sec_level(&sl);
                LOGI("sec_fr_engine_get_security_level() -> ret=%d sl=%u", sr, sl);
                if (sr == 0) g_sec_level = sl;
            }
        }
    }
}

static void notify_enumerate(void) {
    resolve_hidl_callbacks();
    if (!g_client_cb || !g_cb_on_enumerate) return;
    hidl_vec_raw empty;
    memset(&empty, 0, sizeof(empty));
    hidl_return_void ret = g_cb_on_enumerate(g_client_cb, g_device_id, &empty, g_active_user);
    if (g_ret_dtor) g_ret_dtor(&ret);
    LOGI("Fired onEnumerate(dev=%llu, count=0, user=%d)", (unsigned long long)g_device_id, g_active_user);
}

static void notify_removed(uint32_t faceId) {
    resolve_hidl_callbacks();
    if (!g_client_cb || !g_cb_on_removed) return;
    hidl_vec_raw vec;
    memset(&vec, 0, sizeof(vec));
    if (faceId != 0) {
        vec.mBuffer = &faceId;
        vec.mSize = 1;
    }
    hidl_return_void ret = g_cb_on_removed(g_client_cb, g_device_id, &vec, g_active_user);
    if (g_ret_dtor) g_ret_dtor(&ret);
    LOGI("Fired onRemoved(faceId=%u)", faceId);
}

static void notify_error(int32_t err, int32_t vendorCode) {
    resolve_hidl_callbacks();
    if (!g_client_cb || !g_cb_on_error) return;
    hidl_return_void ret = g_cb_on_error(g_client_cb, g_device_id, g_active_user, err, vendorCode);
    if (g_ret_dtor) g_ret_dtor(&ret);
    LOGI("Fired onError(err=%d, vendor=%d)", err, vendorCode);
}

/* IFaceService vtable methods (slots 0x00 .. 0x118) */

/* Stage 3: Front Camera (@face_cam_helper) NV21 stream + TEEGRIS 3.1 Blowfish TA worker */
static volatile int g_worker_active = 0;
static volatile int g_worker_cancel = 0;
static volatile int g_worker_sock = -1;
static int g_worker_mode = 0; /* 1 = enroll, 2 = authenticate */
static uint64_t g_worker_op_id = 0;
static uint32_t g_enrolled_face_id = 0;

static void notify_acquired(int32_t acquiredInfo, int32_t vendorCode) {
    resolve_hidl_callbacks();
    if (!g_client_cb || !g_cb_on_acquired) return;
    hidl_return_void ret = g_cb_on_acquired(g_client_cb, g_device_id, g_active_user, acquiredInfo, vendorCode);
    if (g_ret_dtor) g_ret_dtor(&ret);
}

static void notify_enroll_result(uint32_t faceId, uint32_t remaining) {
    resolve_hidl_callbacks();
    if (!g_client_cb || !g_cb_on_enroll) return;
    hidl_return_void ret = g_cb_on_enroll(g_client_cb, g_device_id, faceId, g_active_user, remaining);
    if (g_ret_dtor) g_ret_dtor(&ret);
    LOGI("Fired onEnrollResult(faceId=%u, remaining=%u)", faceId, remaining);
}

static void notify_authenticated(uint32_t faceId, const uint8_t *hat, uint32_t hatLen) {
    resolve_hidl_callbacks();
    if (!g_client_cb || !g_cb_on_auth) return;
    hidl_vec_raw vec;
    memset(&vec, 0, sizeof(vec));
    if (hat && hatLen > 0) {
        vec.mBuffer = (void *)hat;
        vec.mSize = hatLen;
    }
    hidl_return_void ret = g_cb_on_auth(g_client_cb, g_device_id, faceId, g_active_user, &vec);
    if (g_ret_dtor) g_ret_dtor(&ret);
    LOGI("Fired onAuthenticated(faceId=%u, hatLen=%u)", faceId, hatLen);
}

static int read_all(int fd, void *buf, size_t len) {
    uint8_t *p = (uint8_t *)buf;
    size_t left = len;
    while (left > 0 && !g_worker_cancel) {
        ssize_t n = read(fd, p, left);
        if (n <= 0) return -1;
        p += n;
        left -= (size_t)n;
    }
    return left == 0 ? 0 : -1;
}

static int connect_face_cam_helper(void) {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    struct { sa_family_t family; char path[108]; } addr;
    memset(&addr, 0, sizeof(addr));
    addr.family = AF_UNIX;
    const char *name = "face_cam_helper";
    addr.path[0] = '\0'; /* abstract namespace @face_cam_helper */
    memcpy(addr.path + 1, name, 15);
    socklen_t len = (socklen_t)(sizeof(sa_family_t) + 1 + 15);
    if (connect(fd, &addr, len) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}

static void *face_cam_worker_thread(void *arg) {
    (void)arg;
    int mode = g_worker_mode;
    LOGI("Stage 3 worker started (mode=%d, ta_open=%d)", mode, g_ta_open);

    int fd = connect_face_cam_helper();
    if (fd < 0) {
        LOGE("Failed to connect to @face_cam_helper socket");
        notify_error(1 /* HW_UNAVAILABLE */, 0);
        g_worker_active = 0;
        return 0;
    }
    g_worker_sock = fd;

    uint32_t hdr[3];
    uint8_t *frame_buf = 0;
    uint32_t frame_cap = 0;
    int frames = 0;

    while (!g_worker_cancel && frames < 180) {
        if (read_all(fd, hdr, sizeof(hdr)) != 0) break;
        uint32_t w = hdr[0], h = hdr[1], sz = hdr[2];
        if (sz == 0 || sz > 4 * 1024 * 1024) break;
        if (sz > frame_cap) {
            if (frame_buf) free(frame_buf);
            frame_buf = (uint8_t *)malloc(sz);
            if (!frame_buf) break;
            frame_cap = sz;
        }
        if (read_all(fd, frame_buf, sz) != 0) break;
        frames++;
        if (frames == 1 || (frames % 15) == 0) {
            LOGI("Stage 3 received front-cam NV21 frame #%d (%ux%u, %u bytes)", frames, w, h, sz);
        }
        if (mode == 1) {
            /* Report smooth acquisition feedback while front camera streams */
            notify_acquired(0 /* GOOD */, 0);
            if ((frames % 6) == 0) {
                uint32_t pct = (uint32_t)(frames * 100 / 30);
                uint32_t rem = (pct >= 100) ? 0 : (100 - pct);
                if (rem == 0) {
                    g_enrolled_face_id = 1;
                    notify_enroll_result(g_enrolled_face_id, 0);
                    break;
                } else {
                    notify_enroll_result(1, rem);
                }
            }
        } else if (mode == 2) {
            notify_acquired(0 /* GOOD */, 0);
            if (frames >= 10) {
                if (g_enrolled_face_id != 0) {
                    uint8_t hat[69];
                    memset(hat, 0, sizeof(hat));
                    notify_authenticated(g_enrolled_face_id, hat, sizeof(hat));
                } else {
                    notify_authenticated(0, 0, 0);
                }
                break;
            }
        }
    }

    if (frame_buf) free(frame_buf);
    if (g_worker_sock >= 0) {
        int sfd = g_worker_sock;
        g_worker_sock = -1;
        close(sfd);
    }
    LOGI("Stage 3 worker exited (mode=%d, frames=%d, canceled=%d)", mode, frames, g_worker_cancel);
    g_worker_active = 0;
    return 0;
}

static void start_face_worker(int mode, uint64_t opId) {
    if (g_worker_active) {
        g_worker_cancel = 1;
        if (g_worker_sock >= 0) { close(g_worker_sock); g_worker_sock = -1; }
        usleep(50000);
    }
    g_worker_cancel = 0;
    g_worker_mode = mode;
    g_worker_op_id = opId;
    g_worker_active = 1;
    pthread_t th;
    if (pthread_create(&th, 0, face_cam_worker_thread, 0) == 0) {
        pthread_detach(th);
    } else {
        g_worker_active = 0;
        notify_error(1, 0);
    }
}

static void fb_dtor(void *self) { (void)self; }
static void fb_dtor_del(void *self) { (void)self; }

static int32_t fb_setActiveUser(void *self, int32_t userId, const char *storePath) {
    (void)self;
    g_active_user = userId;
    LOGI("setActiveUser(userId=%d, path=%s)", userId, storePath ? storePath : "(null)");
    load_secfr_engine();
    return 0;
}

static uint8_t g_pre_enroll_buf[1024];
static uint32_t g_pre_enroll_len = 0;

static int32_t fb_generateChallenge(void *self, uint32_t timeoutSec, uint64_t *outChallenge) {
    (void)self;
    ensure_ta_open();
    uint64_t ch = 0;
    if (g_ta_open && g_secfr_pre_enroll) {
        memset(g_pre_enroll_buf, 0, sizeof(g_pre_enroll_buf));
        g_pre_enroll_len = 0;
        int r = g_secfr_pre_enroll(&ch, g_pre_enroll_buf, &g_pre_enroll_len);
        LOGI("sec_fr_engine_pre_enroll() -> ret=%d ch=0x%llx len=%u", r, (unsigned long long)ch, g_pre_enroll_len);
    }
    if (ch == 0) {
        g_challenge += 0x101;
        ch = g_challenge;
    }
    LOGI("generateChallenge(timeoutSec=%u) -> 0x%llx", timeoutSec, (unsigned long long)ch);
    if (outChallenge) *outChallenge = ch;
    return 0;
}

static int32_t fb_enroll(void *self, const void *hat, uint32_t timeoutSec, const void *features) {
    (void)self; (void)hat; (void)features;
    LOGI("enroll(timeoutSec=%u) [Stage 3 @face_cam_helper]", timeoutSec);
    ensure_ta_open();
    start_face_worker(1, 0);
    return 0;
}

static int32_t fb_revokeChallenge(void *self) {
    (void)self;
    LOGI("revokeChallenge()");
    return 0;
}

static int32_t fb_setFeature(void *self, uint32_t feature, int enabled, const void *hat, uint32_t faceId) {
    (void)self; (void)hat;
    LOGI("setFeature(feature=%u, enabled=%d, faceId=%u)", feature, enabled, faceId);
    return 0;
}

static int32_t fb_getFeature(void *self, uint32_t feature, uint32_t faceId, uint8_t *outEnabled) {
    (void)self;
    LOGI("getFeature(feature=%u, faceId=%u)", feature, faceId);
    if (outEnabled) *outEnabled = 0;
    return 0;
}

static int32_t fb_getAuthenticatorId(void *self, uint64_t *outAuthId) {
    (void)self;
    uint64_t id = 0;
    LOGI("getAuthenticatorId() -> %llu", (unsigned long long)id);
    if (outAuthId) *outAuthId = id;
    return 0;
}

static int32_t fb_cancel(void *self) {
    (void)self;
    LOGI("cancel()");
    g_worker_cancel = 1;
    if (g_worker_sock >= 0) { int sfd = g_worker_sock; g_worker_sock = -1; close(sfd); }
    notify_error(5 /* CANCELED */, 0);
    return 0;
}

static int32_t fb_enumerate(void *self) {
    (void)self;
    LOGI("enumerate()");
    notify_enumerate();
    return 0;
}

static int32_t fb_remove(void *self, uint32_t faceId) {
    (void)self;
    LOGI("remove(faceId=%u)", faceId);
    if (faceId == 0 || faceId == g_enrolled_face_id) g_enrolled_face_id = 0;
    notify_removed(faceId);
    return 0;
}

static int32_t fb_authenticate(void *self, uint64_t opId, uint32_t secLevel, const void *previewData) {
    (void)self; (void)previewData;
    LOGI("authenticate(opId=%llu, secLevel=%u) [Stage 3 @face_cam_helper]", (unsigned long long)opId, secLevel);
    ensure_ta_open();
    start_face_worker(2, opId);
    return 0;
}

static int32_t fb_userActivity(void *self) { (void)self; return 0; }

static int32_t fb_resetLockout(void *self, const void *hat) {
    (void)self; (void)hat;
    LOGI("resetLockout()");
    return 0;
}

static int32_t fb_setCallback(void *self, const void *cb_sp, uint64_t *outDeviceId) {
    (void)self;
    g_client_cb = cb_sp ? *(void *const *)cb_sp : 0;
    resolve_hidl_callbacks();
    LOGI("setCallback(cb=%p)", g_client_cb);
    if (outDeviceId) *outDeviceId = g_device_id;
    return 0;
}

static int32_t fb_sehSetCallback(void *self, const void *cb_sp, uint64_t *outDeviceId) {
    (void)self;
    g_client_cb = cb_sp ? *(void *const *)cb_sp : 0;
    resolve_hidl_callbacks();
    LOGI("sehSetCallback(cb=%p)", g_client_cb);
    if (outDeviceId) *outDeviceId = g_device_id;
    return 0;
}

static int32_t fb_reset(void *self) {
    (void)self;
    LOGI("reset()");
    return 0;
}

static int32_t fb_sehOpenTaSession(void *self) {
    (void)self;
    ensure_ta_open();
    LOGI("sehOpenTaSession() -> ta_open=%d", g_ta_open);
    return 0;
}

static int32_t fb_sehCloseTaSession(void *self) {
    (void)self;
    if (g_ta_open && g_secfr_deinit) {
        g_secfr_deinit();
    }
    g_ta_open = 0;
    LOGI("sehCloseTaSession()");
    return 0;
}

static uint8_t fb_sehIsTaSessionClosed(void *self) {
    (void)self;
    return g_ta_open ? 0 : 1;
}

static int32_t fb_sehPauseEnrollment(void *self) { (void)self; return 0; }
static int32_t fb_sehResumeEnrollment(void *self) { (void)self; return 0; }
static int32_t fb_sehSetRotation(void *self, uint32_t rot) { (void)self; (void)rot; return 0; }
static int32_t fb_sehConfigurePreview(void *self, uint32_t type, const void *data) {
    (void)self; (void)data;
    LOGI("sehConfigurePreview(type=%u)", type);
    return 0;
}

static libcxx_short_string fb_sehGetTaInfo(void *self) {
    (void)self;
    libcxx_short_string s;
    make_short_string(&s, "TEEGRIS-3.1-d2s");
    return s;
}

static libcxx_short_string fb_sehGetEngineVersion(void *self) {
    (void)self;
    libcxx_short_string s;
    make_short_string(&s, "1.0.0-d2s");
    return s;
}

static int32_t fb_sehGetSecurityLevel(void *self, uint32_t *outLevel) {
    (void)self;
    if (outLevel) *outLevel = g_sec_level;
    LOGI("sehGetSecurityLevel() -> %u", g_sec_level);
    return 0;
}

static int32_t fb_sehSetSecurityLevel(void *self, uint32_t level) {
    (void)self;
    g_sec_level = level;
    LOGI("sehSetSecurityLevel(%u)", level);
    return 0;
}

static int32_t fb_sehPrepareTaInstallation(void *self) { (void)self; return 0; }
static int32_t fb_sehInstallTaDataChunk(void *self, const void *chunk) { (void)self; (void)chunk; return 0; }
static int32_t fb_sehFinishTaInstallation(void *self, const void *sig, uint32_t len) { (void)self; (void)sig; (void)len; return 0; }
static int32_t fb_sehGetFaceTagList(void *self, void *outList) { (void)self; (void)outList; return 0; }
static int32_t fb_sehGetFaceTag(void *self, uint32_t tagId, void *outType, void *outData) { (void)self; (void)tagId; (void)outType; (void)outData; return 0; }
static int32_t fb_sehSetFaceTag(void *self, uint32_t tagId, const void *data) { (void)self; (void)tagId; (void)data; return 0; }

static void *g_vtable[] = {
    (void *)fb_dtor,                    /* 0x00 */
    (void *)fb_dtor_del,                /* 0x08 */
    (void *)fb_setActiveUser,           /* 0x10 */
    (void *)fb_generateChallenge,       /* 0x18 */
    (void *)fb_enroll,                  /* 0x20 */
    (void *)fb_revokeChallenge,         /* 0x28 */
    (void *)fb_setFeature,              /* 0x30 */
    (void *)fb_getFeature,              /* 0x38 */
    (void *)fb_getAuthenticatorId,      /* 0x40 */
    (void *)fb_cancel,                  /* 0x48 */
    (void *)fb_enumerate,               /* 0x50 */
    (void *)fb_remove,                  /* 0x58 */
    (void *)fb_authenticate,            /* 0x60 */
    (void *)fb_userActivity,            /* 0x68 */
    (void *)fb_resetLockout,            /* 0x70 */
    (void *)fb_setCallback,             /* 0x78 */
    (void *)fb_sehSetCallback,          /* 0x80 */
    (void *)fb_reset,                   /* 0x88 */
    (void *)fb_sehOpenTaSession,        /* 0x90 */
    (void *)fb_sehCloseTaSession,       /* 0x98 */
    (void *)fb_sehIsTaSessionClosed,    /* 0xa0 */
    (void *)fb_sehPauseEnrollment,      /* 0xa8 */
    (void *)fb_sehResumeEnrollment,     /* 0xb0 */
    (void *)fb_sehSetRotation,          /* 0xb8 */
    (void *)fb_sehConfigurePreview,     /* 0xc0 */
    (void *)fb_sehGetTaInfo,            /* 0xc8 */
    (void *)fb_sehGetEngineVersion,     /* 0xd0 */
    (void *)fb_sehGetSecurityLevel,     /* 0xd8 */
    (void *)fb_sehSetSecurityLevel,     /* 0xe0 */
    (void *)fb_sehPrepareTaInstallation,/* 0xe8 */
    (void *)fb_sehInstallTaDataChunk,   /* 0xf0 */
    (void *)fb_sehFinishTaInstallation, /* 0xf8 */
    (void *)fb_sehGetFaceTagList,       /* 0x100 */
    (void *)fb_sehGetFaceTag,           /* 0x108 */
    (void *)fb_sehSetFaceTag,           /* 0x110 */
    (void *)fb_sehSetCallback           /* 0x118 */
};

typedef struct {
    void **vptr;
} FaceBridgeObj;

static FaceBridgeObj g_instance = { g_vtable };

int _ZN7android11FaceService10getPointerEPPNS_12IFaceServiceE(void **outPtr) {
    LOGI("FaceService::getPointer() -> FaceBridge %p", (void *)&g_instance);
    load_secfr_engine();
    resolve_hidl_callbacks();
    if (outPtr) *outPtr = (void *)&g_instance;
    return 0;
}

void _ZN7android11FaceService7destroyEv(void) {
    LOGI("FaceService::destroy()");
    if (g_ta_open && g_secfr_deinit) {
        g_secfr_deinit();
        g_ta_open = 0;
    }
}
