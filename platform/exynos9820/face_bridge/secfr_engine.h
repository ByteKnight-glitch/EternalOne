#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Exported C API of One UI 4.1 SM-N975F /system/lib64/libsecfr_engine.so (TEEGRIS 3.1) */
int sec_fr_engine_init(void);
int sec_fr_engine_init_library(void);
int sec_fr_engine_deinit(void);
int sec_fr_engine_pre_enroll(uint64_t *challenge);
int sec_fr_engine_init_enroll(int userId, const void *hat, size_t hatSize);
int sec_fr_engine_on_enroll_frame(const void *frame, size_t size, void *result);
int sec_fr_engine_enrolled(void);
int sec_fr_engine_init_authenticate(uint64_t operationId);
int sec_fr_engine_on_authenticate_frame(const void *frame, size_t size, void *result);
int sec_fr_engine_authenticated(void *hatOut);
uint64_t sec_fr_engine_get_auth_id(void);
int sec_fr_engine_get_security_level(void);
int sec_fr_engine_is_secure_camera_enabled(void);
int sec_fr_engine_get_preview_frame_nv21(void *buf, int *width, int *height);
int sec_fr_engine_get_preview_frame_nv21_done(void);

#ifdef __cplusplus
}
#endif
