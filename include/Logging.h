#ifndef __LOGGING_H__
#define __LOGGING_H__

#include <stdio.h>
#include <stdlib.h>

#define LOGI(fmt, ...) (fprintf(stderr, "INFO: " fmt "\n", ##__VA_ARGS__))
#define LOGD(fmt, ...) (fprintf(stderr, "DEBUG: " fmt "\n", ##__VA_ARGS__))
#define LOGW(fmt, ...) (fprintf(stderr, "WARNING: " fmt "\n", ##__VA_ARGS__))
#define LOGE(fmt, ...) (fprintf(stderr, "ERROR: " fmt "\n", ##__VA_ARGS__))

#define DBG(fmt, expr) (fprintf(stderr, "%s:%d " #expr " = " fmt "\n", expr))
#define DIE(fmt, ...)  (fprintf(stderr, "DIE: " fmt, ##__VA_ARGS__), abort())

#endif // __LOGGING_H__
