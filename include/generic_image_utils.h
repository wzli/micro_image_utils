#pragma once
#include "generic_utils.h"

typedef struct {
    int16_t x;
    int16_t y;
} ImagePoint;

#define IMG_MATRIX_TYPEDEF(NAME, TYPE) \
    typedef struct {                   \
        TYPE* data;                    \
        ImagePoint size;               \
    } NAME

// type generic macro functions for image manipulation

#define PIXEL(MAT, ROW, COL) (MAT).data[(ROW) * (MAT).size.x + (COL)]

#define FOR_EACH_NESTED_PIXEL(MAT, LEVEL)                                 \
    for (int16_t LEVEL##row = 0; LEVEL##row < (MAT).size.y; ++LEVEL##row) \
        for (int16_t LEVEL##col = 0; LEVEL##col < (MAT).size.x; ++LEVEL##col)

#define FOR_EACH_PIXEL(MAT) FOR_EACH_NESTED_PIXEL(MAT, )

#define IMG_IS_VALID(MAT) ((MAT).data && (MAT).size.x > 0 && (MAT).size.y > 0)

#define IMG_CHECK_BOUNDS(MAT, ROW, COL, OFFSET)                                   \
    ((ROW) >= (OFFSET) && (COL) >= (OFFSET) && (ROW) + (OFFSET) < (MAT).size.y && \
            (COL) + (OFFSET) < (MAT).size.x)

#define IMG_PIXEL_COUNT(MAT) ((MAT).size.y * (MAT).size.x)

#define IMG_SET_SIZE(DST, N_COLS, N_ROWS) ((DST).size.x = (N_COLS), (DST).size.y = (N_ROWS))

#define IMG_COPY(DST, SRC)                                                   \
    do {                                                                     \
        (DST).size = (SRC).size;                                             \
        FOR_EACH_PIXEL(SRC) { PIXEL(DST, row, col) = PIXEL(SRC, row, col); } \
    } while (0)

#define IMG_FILL(MAT, VAL) FOR_EACH_PIXEL(MAT)(PIXEL(MAT, row, col) = (VAL))

#define IMG_PIXEL_SUM(SUM, MAT) FOR_EACH_PIXEL(MAT)(SUM += PIXEL(MAT, row, col))

#define IMG_PIXEL_MAX(MAX_VAL, MAT) \
    FOR_EACH_PIXEL(MAT)(MAX_VAL = MAX(MAX_VAL, PIXEL(MAT, row, col)))

#define IMG_PIXEL_MIN(MIN_VAL, MAT) \
    FOR_EACH_PIXEL(MAT)(MIN_VAL = MIN(MIN_VAL, PIXEL(MAT, row, col)))

#define IMG_PIXEL_LATCH_INDEX(VAL, ROW, COL, COMP, MAT) \
    FOR_EACH_PIXEL(MAT)                                 \
    if (COMP(PIXEL(MAT, row, col), VAL))                \
    ((ROW) = row, (COL) = col, (VAL) = PIXEL(MAT, row, col))

#define IMG_PIXEL_AVERAGE(AVG, MAT)  \
    do {                             \
        IMG_PIXEL_SUM(AVG, MAT);     \
        AVG /= IMG_PIXEL_COUNT(MAT); \
    } while (0)

#define IMG_PIXEL_WEIGHTED_SUM(SUM, KERNEL, MAT, ROW, COL) \
    FOR_EACH_NESTED_PIXEL(KERNEL, k_)                      \
    ((SUM) += PIXEL(KERNEL, k_row, k_col) * PIXEL(MAT, k_row + (ROW), k_col + (COL)))

#define IMG_VALID_PADDING(DST, SRC, KERNEL) \
    IMG_SET_SIZE(DST, (SRC).size.x - (KERNEL).size.x + 1, (SRC).size.y - (KERNEL).size.y + 1)

#define IMG_CONVOLUTION(DST, SRC, KERNEL, SCALE, CLAMP_MIN, CLAMP_MAX)     \
    do {                                                                   \
        const int16_t img_dst_w = (SRC).size.x - (KERNEL).size.x + 1;      \
        const int16_t img_dst_h = (SRC).size.y - (KERNEL).size.y + 1;      \
        for (int16_t row = 0; row < img_dst_h; ++row) {                    \
            for (int16_t col = 0; col < img_dst_w; ++col) {                \
                int32_t value = 0;                                         \
                IMG_PIXEL_WEIGHTED_SUM(value, KERNEL, SRC, row, col);      \
                (DST).data[row * img_dst_w + col] =                        \
                        CLAMP(value * SCALE, CLAMP_MIN, CLAMP_MAX);        \
            }                                                              \
        }                                                                  \
        IMG_SET_SIZE(DST, img_dst_w, img_dst_h);                           \
    } while (0)

#define IMG_REDUCE_FILTER(DST, SRC, BLOCK_SIZE, REDUCE_FUNC)                             \
    do {                                                                                 \
        const int16_t img_src_w = (SRC).size.x;                                          \
        const int16_t img_src_h = (SRC).size.y;                                          \
        const int16_t img_dst_w = img_src_w - ((BLOCK_SIZE) - 1);                        \
        for (int16_t row = 0; row < img_src_h; ++row) {                                  \
            for (int16_t col = 0; col < img_dst_w; ++col) {                              \
                (DST).data[row * img_dst_w + col] = (SRC).data[row * img_src_w + col];   \
                for (int16_t index = 1; index < (BLOCK_SIZE); ++index) {                 \
                    (DST).data[row * img_dst_w + col] = REDUCE_FUNC(                     \
                            (DST).data[row * img_dst_w + col],                           \
                            (SRC).data[row * img_src_w + col + index]);                  \
                }                                                                        \
            }                                                                            \
        }                                                                                \
        IMG_SET_SIZE(DST, img_dst_w, img_src_h - ((BLOCK_SIZE) - 1));                    \
        FOR_EACH_PIXEL(DST) {                                                            \
            for (int16_t index = 1; index < (BLOCK_SIZE); ++index) {                     \
                PIXEL(DST, row, col) =                                                   \
                        REDUCE_FUNC(PIXEL(DST, row, col), PIXEL(DST, row + index, col)); \
            }                                                                            \
        }                                                                                \
    } while (0)

#define IMG_THRESHOLD(DST, SRC, THRESH)                                           \
    do {                                                                          \
        (DST).size = (SRC).size;                                                  \
        FOR_EACH_PIXEL(SRC) {                                                     \
            PIXEL(DST, row, col) = (PIXEL(SRC, row, col) > (THRESH)) * UINT8_MAX; \
        }                                                                         \
    } while (0)

#define IMG_CROP(DST, SRC, TOP_LEFT)                                                             \
    if (IMG_CHECK_BOUNDS(SRC, (TOP_LEFT).y, (TOP_LEFT).x, 0) &&                                  \
            IMG_CHECK_BOUNDS(                                                                    \
                    SRC, (TOP_LEFT).y + (DST).size.y - 1, (TOP_LEFT).x + (DST).size.x - 1, 0)) { \
        FOR_EACH_NESTED_PIXEL(DST, c_) {                                                         \
            PIXEL(DST, c_row, c_col) = PIXEL(SRC, c_row + (TOP_LEFT).y, c_col + (TOP_LEFT).x);   \
        }                                                                                        \
    } else                                                                                       \
        IMG_SET_SIZE(DST, 0, 0)

#define IMG_PASTE(DST, SRC, TOP_LEFT)                                                          \
    if (IMG_CHECK_BOUNDS(DST, (TOP_LEFT).y, (TOP_LEFT).x, 0) &&                                \
            IMG_CHECK_BOUNDS(                                                                  \
                    DST, (TOP_LEFT).y + (SRC).size.y - 1, (TOP_LEFT).x + (SRC).size.x - 1, 0)) \
        FOR_EACH_PIXEL(SRC)                                                                    \
    PIXEL(DST, row + (TOP_LEFT).y, col + (TOP_LEFT).x) = PIXEL(SRC, row, col);

#define IMG_FLIP_INPLACE(MAT, F_ROW, F_COL)                   \
    FOR_EACH_PIXEL(MAT)                                       \
    if (row < (F_ROW) || col < (F_COL)) {                     \
        SWAP(PIXEL(MAT, row, col), PIXEL(MAT, F_ROW, F_COL)); \
    } else                                                    \
        break

#define IMG_FLIP(DST, SRC, F_ROW, F_COL)                                             \
    do {                                                                             \
        (DST).size = (SRC).size;                                                     \
        if ((DST).data != (SRC).data) {                                              \
            FOR_EACH_PIXEL(SRC) { PIXEL(DST, row, col) = PIXEL(SRC, F_ROW, F_COL); } \
        } else {                                                                     \
            IMG_FLIP_INPLACE(SRC, F_ROW, F_COL);                                     \
        }                                                                            \
    } while (0)

#define IMG_VFLIP(DST, SRC) IMG_FLIP(DST, SRC, (SRC).size.y - 1 - row, col)
#define IMG_HFLIP(DST, SRC) IMG_FLIP(DST, SRC, row, (SRC).size.x - 1 - col)

#define IMG_TRANSPOSE(DST, SRC)         \
    if ((SRC).size.y == (SRC).size.x) { \
        IMG_FLIP(DST, SRC, col, row);   \
    } else                              \
        IMG_SET_SIZE(DST, 0, 0)

#define IMG_NORMALIZE_RANGE(DST, SRC, MIN, MAX)                                              \
    do {                                                                                     \
        (DST).size = (SRC).size;                                                             \
        FOR_EACH_PIXEL(SRC) {                                                                \
            int64_t val = (((int64_t) PIXEL(SRC, row, col) - (int64_t) (MIN)) * UINT8_MAX) / \
                          ((int64_t) (MAX) - (int64_t) (MIN));                               \
            PIXEL(DST, row, col) = CLAMP(val, 0, UINT8_MAX);                                 \
        }                                                                                    \
    } while (0)

#define IMG_NORMALIZE(DST, SRC)                                  \
    do {                                                         \
        int32_t min_pixel = PIXEL(SRC, 0, 0);                    \
        int32_t max_pixel = PIXEL(SRC, 0, 0);                    \
        IMG_PIXEL_MIN(min_pixel, SRC);                           \
        IMG_PIXEL_MAX(max_pixel, SRC);                           \
        if (max_pixel == min_pixel) {                            \
            (DST).size = (SRC).size;                             \
            IMG_FILL(DST, 0);                                    \
        } else {                                                 \
            IMG_NORMALIZE_RANGE(DST, SRC, min_pixel, max_pixel); \
        }                                                        \
    } while (0)
