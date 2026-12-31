typedef unsigned char uint8_t;
typedef signed char int8_t;
typedef int int32_t;
typedef unsigned int uint32_t;
typedef unsigned long uint64_t;
typedef long int64_t;
typedef unsigned long size_t;
typedef long ssize_t;
typedef unsigned short sa_family_t;
typedef unsigned int socklen_t;

extern int printf(const char *fmt, ...);
extern int strcmp(const char *a, const char *b);
extern void *memset(void *s, int c, size_t n);
extern void *memcpy(void *dst, const void *src, size_t n);
extern void *malloc(size_t n);
extern void free(void *p);
extern unsigned int sleep(unsigned int s);
extern int usleep(unsigned int usec);
extern int close(int fd);
extern ssize_t write(int fd, const void *buf, size_t count);
extern int socket(int domain, int type, int protocol);
extern int bind(int sockfd, const void *addr, socklen_t addrlen);
extern int listen(int sockfd, int backlog);
extern int accept(int sockfd, void *addr, socklen_t *addrlen);
extern int __android_log_print(int prio, const char *tag, const char *fmt, ...);

#define AF_UNIX 1
#define SOCK_STREAM 1
#define ANDROID_LOG_INFO 4
#define ANDROID_LOG_ERROR 6
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "FaceCamHelper", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "FaceCamHelper", __VA_ARGS__)

/* Android NDK Camera2 & MediaNDK opaque types and structs */
typedef void ACameraManager;
typedef void ACameraDevice;
typedef void ACaptureRequest;
typedef void ACameraCaptureSession;
typedef void ACaptureSessionOutputContainer;
typedef void ACaptureSessionOutput;
typedef void ACameraOutputTarget;
typedef void AImageReader;
typedef void AImage;
typedef void ANativeWindow;

typedef struct {
    void *context;
    void (*onDisconnected)(void *context, ACameraDevice *device);
    void (*onError)(void *context, ACameraDevice *device, int error);
} ACameraDevice_StateCallbacks;

typedef struct {
    void *context;
    void (*onClosed)(void *context, ACameraCaptureSession *session);
    void (*onReady)(void *context, ACameraCaptureSession *session);
    void (*onActive)(void *context, ACameraCaptureSession *session);
} ACameraCaptureSession_stateCallbacks;

typedef struct {
    void *context;
    void (*onImageAvailable)(void *context, AImageReader *reader);
} AImageReader_ImageListener;

#define AIMAGE_FORMAT_YUV_420_888 0x23
#define TEMPLATE_PREVIEW 1
#define CAM_W 640
#define CAM_H 480
#define NV21_SIZE (CAM_W * CAM_H * 3 / 2)

extern ACameraManager *ACameraManager_create(void);
extern void ACameraManager_delete(ACameraManager *manager);
extern int ACameraManager_openCamera(ACameraManager *manager, const char *cameraId,
                                     ACameraDevice_StateCallbacks *callback, ACameraDevice **device);
extern int ACameraDevice_close(ACameraDevice *device);
extern int ACameraDevice_createCaptureRequest(const ACameraDevice *device, int templateId,
                                              ACaptureRequest **request);
extern void ACaptureRequest_free(ACaptureRequest *request);
extern int ACameraOutputTarget_create(ANativeWindow *window, ACameraOutputTarget **output);
extern void ACameraOutputTarget_free(ACameraOutputTarget *output);
extern int ACaptureRequest_addTarget(ACaptureRequest *request, const ACameraOutputTarget *output);
extern int ACaptureSessionOutputContainer_create(ACaptureSessionOutputContainer **container);
extern void ACaptureSessionOutputContainer_free(ACaptureSessionOutputContainer *container);
extern int ACaptureSessionOutput_create(ANativeWindow *anw, ACaptureSessionOutput **output);
extern void ACaptureSessionOutput_free(ACaptureSessionOutput *output);
extern int ACaptureSessionOutputContainer_add(ACaptureSessionOutputContainer *container,
                                              const ACaptureSessionOutput *output);
extern int ACameraDevice_createCaptureSession(ACameraDevice *device,
                                              const ACaptureSessionOutputContainer *outputs,
                                              const ACameraCaptureSession_stateCallbacks *callbacks,
                                              ACameraCaptureSession **session);
extern int ACameraCaptureSession_setRepeatingRequest(ACameraCaptureSession *session,
                                                     void *callbacks, int numRequests,
                                                     ACaptureRequest **requests, int *captureSequenceId);
extern int ACameraCaptureSession_stopRepeating(ACameraCaptureSession *session);
extern void ACameraCaptureSession_close(ACameraCaptureSession *session);

extern int AImageReader_newWithUsage(int32_t width, int32_t height, int32_t format, uint64_t usage, int32_t maxImages,
                                     AImageReader **reader);
extern void ABinderProcess_startThreadPool(void);
extern int fflush(void *stream);
extern void AImageReader_delete(AImageReader *reader);
extern int AImageReader_getWindow(AImageReader *reader, ANativeWindow **window);
extern int AImageReader_setImageListener(AImageReader *reader, AImageReader_ImageListener *listener);
extern int AImageReader_acquireLatestImage(AImageReader *reader, AImage **image);
extern void AImage_delete(AImage *image);
extern int AImage_getPlaneData(const AImage *image, int planeIdx, uint8_t **data, int *dataLength);
extern int AImage_getPlaneRowStride(const AImage *image, int planeIdx, int32_t *rowStride);
extern int AImage_getPlanePixelStride(const AImage *image, int planeIdx, int32_t *pixelStride);

static volatile int g_test_mode = 0;
static volatile int g_frame_count = 0;
static volatile int g_client_fd = -1;
static volatile int g_stop_stream = 0;
static uint8_t *g_nv21_buf = 0;

static int write_all(int fd, const void *buf, size_t len) {
    const uint8_t *p = (const uint8_t *)buf;
    size_t left = len;
    while (left > 0) {
        ssize_t n = write(fd, p, left);
        if (n <= 0) return -1;
        p += n;
        left -= (size_t)n;
    }
    return 0;
}

static void on_dev_disc(void *ctx, ACameraDevice *dev) { (void)ctx; (void)dev; g_stop_stream = 1; }
static void on_dev_err(void *ctx, ACameraDevice *dev, int err) { (void)ctx; (void)dev; LOGE("cam error %d", err); g_stop_stream = 1; }
static void on_sess_closed(void *ctx, ACameraCaptureSession *s) { (void)ctx; (void)s; }
static void on_sess_ready(void *ctx, ACameraCaptureSession *s) { (void)ctx; (void)s; }
static void on_sess_active(void *ctx, ACameraCaptureSession *s) { (void)ctx; (void)s; }

static void on_image_available(void *ctx, AImageReader *reader) {
    (void)ctx;
    AImage *img = 0;
    int rc = AImageReader_acquireLatestImage(reader, &img);
    if (rc != 0 || !img) {
        static int logged = 0;
        if (g_test_mode && logged < 3) { printf("acquireLatestImage rc=%d img=%p\n", rc, img); fflush(0); logged++; }
        return;
    }

    uint8_t *yData = 0, *uData = 0, *vData = 0;
    int yLen = 0, uLen = 0, vLen = 0;
    int32_t yRow = 0, uRow = 0, vRow = 0;
    int32_t uPix = 0, vPix = 0;

    if (AImage_getPlaneData(img, 0, &yData, &yLen) == 0 &&
        AImage_getPlaneData(img, 1, &uData, &uLen) == 0 &&
        AImage_getPlaneData(img, 2, &vData, &vLen) == 0 &&
        AImage_getPlaneRowStride(img, 0, &yRow) == 0 &&
        AImage_getPlaneRowStride(img, 1, &uRow) == 0 &&
        AImage_getPlaneRowStride(img, 2, &vRow) == 0 &&
        AImage_getPlanePixelStride(img, 1, &uPix) == 0 &&
        AImage_getPlanePixelStride(img, 2, &vPix) == 0) {

        /* Pack Y plane */
        uint8_t *dst = g_nv21_buf;
        for (int r = 0; r < CAM_H; r++) {
            memcpy(dst + r * CAM_W, yData + r * yRow, CAM_W);
        }
        /* Pack VU interleaved (NV21) */
        uint8_t *uvDst = dst + CAM_W * CAM_H;
        for (int r = 0; r < CAM_H / 2; r++) {
            for (int c = 0; c < CAM_W / 2; c++) {
                uvDst[r * CAM_W + c * 2 + 0] = vData[r * vRow + c * vPix];
                uvDst[r * CAM_W + c * 2 + 1] = uData[r * uRow + c * uPix];
            }
        }

        g_frame_count++;
        if (g_test_mode) {
            uint64_t sum = 0;
            for (int i = 0; i < CAM_W * CAM_H; i += 64) sum += g_nv21_buf[i];
            printf("Frame #%d captured (%dx%d NV21=%d bytes, avgY=%lu)\n",
                   g_frame_count, CAM_W, CAM_H, NV21_SIZE, (unsigned long)(sum / (CAM_W * CAM_H / 64)));
        } else if (g_client_fd >= 0) {
            uint32_t hdr[3] = { CAM_W, CAM_H, NV21_SIZE };
            if (write_all(g_client_fd, hdr, sizeof(hdr)) != 0 ||
                write_all(g_client_fd, g_nv21_buf, NV21_SIZE) != 0) {
                g_stop_stream = 1;
            }
        }
    }
    AImage_delete(img);
}

static int run_camera_session(int max_frames) {
    g_frame_count = 0;
    g_stop_stream = 0;
    ACameraManager *mgr = ACameraManager_create();
    if (!mgr) { LOGE("ACameraManager_create failed"); return -1; }

    AImageReader *reader = 0;
    if (AImageReader_newWithUsage(CAM_W, CAM_H, AIMAGE_FORMAT_YUV_420_888, 3ULL /* CPU_READ_OFTEN */, 12, &reader) != 0) {
        LOGE("AImageReader_newWithUsage failed");
        ACameraManager_delete(mgr);
        return -1;
    }

    ANativeWindow *win = 0;
    AImageReader_getWindow(reader, &win);

    ACameraDevice *dev = 0;
    ACameraDevice_StateCallbacks devCb = { 0, on_dev_disc, on_dev_err };
    int rc = ACameraManager_openCamera(mgr, "1", &devCb, &dev);
    if (rc != 0 || !dev) {
        LOGE("openCamera(1) failed rc=%d", rc);
        if (g_test_mode) printf("openCamera(1) failed rc=%d\n", rc);
        AImageReader_delete(reader);
        ACameraManager_delete(mgr);
        return -1;
    }

    ACaptureSessionOutputContainer *outputs = 0;
    ACaptureSessionOutput *sessOut = 0;
    ACaptureSessionOutputContainer_create(&outputs);
    ACaptureSessionOutput_create(win, &sessOut);
    ACaptureSessionOutputContainer_add(outputs, sessOut);

    ACameraCaptureSession *session = 0;
    ACameraCaptureSession_stateCallbacks sessCb = { 0, on_sess_closed, on_sess_ready, on_sess_active };
    rc = ACameraDevice_createCaptureSession(dev, outputs, &sessCb, &session);
    if (rc != 0 || !session) {
        LOGE("createCaptureSession failed rc=%d", rc);
        if (g_test_mode) printf("createCaptureSession failed rc=%d\n", rc);
    } else {
        ACaptureRequest *req = 0;
        ACameraOutputTarget *target = 0;
        int r1 = ACameraDevice_createCaptureRequest(dev, TEMPLATE_PREVIEW, &req);
        int r2 = ACameraOutputTarget_create(win, &target);
        int r3 = ACaptureRequest_addTarget(req, target);
        int r4 = ACameraCaptureSession_setRepeatingRequest(session, 0, 1, &req, 0);
        if (g_test_mode) { printf("req=%d tgt=%d add=%d rep=%d\n", r1, r2, r3, r4); fflush(0); }

        int ticks = 0;
        while (!g_stop_stream && (max_frames <= 0 || g_frame_count < max_frames) && ticks < 250) {
            on_image_available(0, reader);
            usleep(33000);
            ticks++;
        }

        ACameraCaptureSession_stopRepeating(session);
        ACameraCaptureSession_close(session);
        ACameraOutputTarget_free(target);
        ACaptureRequest_free(req);
    }

    ACaptureSessionOutput_free(sessOut);
    ACaptureSessionOutputContainer_free(outputs);
    ACameraDevice_close(dev);
    AImageReader_delete(reader);
    ACameraManager_delete(mgr);
    return 0;
}

typedef struct {
    sa_family_t sun_family;
    char sun_path[108];
} sockaddr_un_t;

int main(int argc, char **argv) {
    ABinderProcess_startThreadPool();
    g_nv21_buf = (uint8_t *)malloc(NV21_SIZE);
    if (!g_nv21_buf) return 1;

    if (argc > 1 && strcmp(argv[1], "--test") == 0) {
        g_test_mode = 1;
        printf("Testing front camera (id=1) 640x480 NV21 capture...\n");
        int rc = run_camera_session(5);
        free(g_nv21_buf);
        return rc == 0 && g_frame_count > 0 ? 0 : 1;
    }

    int sfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sfd < 0) return 1;
    sockaddr_un_t addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    const char *name = "face_cam_helper";
    addr.sun_path[0] = '\0';
    memcpy(addr.sun_path + 1, name, 15);
    socklen_t alen = (socklen_t)(sizeof(sa_family_t) + 1 + 15);
    if (bind(sfd, &addr, alen) < 0 || listen(sfd, 2) < 0) {
        LOGE("bind/listen @face_cam_helper failed");
        return 1;
    }
    LOGI("Listening on @face_cam_helper");
    while (1) {
        int cfd = accept(sfd, 0, 0);
        if (cfd < 0) continue;
        LOGI("Client connected -> starting front camera stream");
        g_client_fd = cfd;
        run_camera_session(0);
        g_client_fd = -1;
        close(cfd);
        LOGI("Client disconnected -> camera closed (frames=%d)", g_frame_count);
    }
    return 0;
}
