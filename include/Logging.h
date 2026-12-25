#ifndef __LOGGING_H__
#define __LOGGING_H__

#include <stdio.h>
#include <stdlib.h>

#ifdef __ANDROID__
#include <android/log.h>
#endif // __ANDROID__

#if !defined(__NO_LOG__)
#  define LOGI(fmt, ...) (fprintf(stderr, "INFO: " fmt "\n", ##__VA_ARGS__))
#  define LOGD(fmt, ...) (fprintf(stderr, "DEBUG: " fmt "\n", ##__VA_ARGS__))
#  define LOGW(fmt, ...) (fprintf(stderr, "WARNING: " fmt "\n", ##__VA_ARGS__))
#  define LOGE(fmt, ...) (fprintf(stderr, "ERROR: " fmt "\n", ##__VA_ARGS__))
#elif defined(__ANDROID__) // logcat
#  define TAG "AVM"
#  define LOGI(fmt, ...) (fprintf(stderr, "INFO: " fmt "\n", ##__VA_ARGS__), __android_log_print(ANDROID_LOG_INFO, TAG, fmt, ##__VA_ARGS__))
#  define LOGD(fmt, ...) (fprintf(stderr, "DEBUG: " fmt "\n", ##__VA_ARGS__), __android_log_print(ANDROID_LOG_DEBUG, TAG, fmt, ##__VA_ARGS__))
#  define LOGW(fmt, ...) (fprintf(stderr, "WARNING: " fmt "\n", ##__VA_ARGS__), __android_log_print(ANDROID_LOG_WARN, TAG, fmt, ##__VA_ARGS__))
#  define LOGE(fmt, ...) (fprintf(stderr, "ERROR: " fmt "\n", ##__VA_ARGS__), __android_log_print(ANDROID_LOG_ERROR, TAG, fmt, ##__VA_ARGS__))
#else
#  define LOGI(fmt, ...)
#  define LOGD(fmt, ...)
#  define LOGW(fmt, ...)
#  define LOGE(fmt, ...)
#endif // __NO_LOG__

#define DBG(fmt, expr) (fprintf(stderr, "%s:%d: " #expr " = " fmt "\n", __FILE__, __LINE__, expr))
#define DIE(fmt, ...)  (fprintf(stderr, "DIE: " fmt, ##__VA_ARGS__), abort())

#endif // __LOGGING_H__
