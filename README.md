# Micro Image Utils

A lightweight, portable C99 image processing library designed for resource-constrained embedded microcontrollers.

## Features & Overview

- **Zero dynamic memory allocation** — all frame buffers and scratch windows are caller-managed (`ImageMatrix` wraps a caller-supplied pointer and `ImagePoint` dimensions).
- **No hidden intermediate buffers** — algorithms operate directly on caller-provided buffers (with `img_median_filter` accepting an explicit `window` matrix).
- **C99 compliant, minimal dependencies** — configured in [`Makefile`](./Makefile) with `-std=c99 -Wall -Wextra -Wpedantic -Werror=double-promotion` and links only against the standard math library (`-lm`).
- **Matrix types & generic macros** — typed image matrices (`uint8_t`, `int8_t`, `int32_t`, complex `Vector2f`) backed by type-generic macros for pixel access, iteration, statistics, cropping, pasting, flipping, transposing, thresholding, and normalization.
- **Filters** — 2D convolution (with built-in 3×3 sharpen, edge-detect, Sobel X/Y, and Laplacian kernels, plus custom kernels such as blur), max/min (dilation/erosion), and quickselect-based median filtering.
- **Geometric transforms & interpolation** — resize, rotate, and general 2×2 affine transforms (e.g., scaling, shearing, skewing) with nearest-neighbor, bilinear, and bicubic interpolation.
- **Histogram & thresholding** — 256-bin histogram computation and Otsu's automatic binary thresholding.
- **Drawing primitives** — Bresenham line drawing, axis-aligned boxes/rectangles, arbitrary polygons, and regular polygons with configurable thickness.
- **Domain transforms** — Hough line transform, plus inline wrappers integrating the bundled [`mfft`](https://github.com/wzli/mfft) 2D Fast Fourier Transform and [`distance_transform`](https://github.com/wzli/distance_transform) 2D Manhattan and squared Euclidean distance transforms.
- **Format helpers** — RGB888-to-grayscale conversion and binary PGM (`P5`) export.

## Requirements

- C99-compliant compiler (the `Makefile` defaults to `gcc`)
- Standard C math library (`-lm`)
- `make` (for building and running the included unit tests)
- Git submodules:
  - [`submodules/mfft`](https://github.com/wzli/mfft) (linked via `include/mfft.h` and `src/mfft.c`)
  - [`submodules/distance_transform`](https://github.com/wzli/distance_transform) (linked via `include/distance_transform.h` and `src/distance_transform.c`)

## Build & Test

Clone the repository with submodules:

```bash
git clone --recurse-submodules https://github.com/wzli/micro_image_utils.git
cd micro_image_utils
```

If the repository was already cloned without submodules, initialize them first:

```bash
git submodule update --init --recursive
```

Build and run the unit test suite:

```bash
make
./build/test
```

Optional build targets/flags defined in [`Makefile`](./Makefile):

```bash
# Debug build (-Og -g -DDEBUG instead of -Ofast -DNDEBUG)
make mode=debug

# Override compiler or build directory
make CC=clang BUILD_DIR=./out

# Remove build artifacts
make clean
```

To integrate into another project, add `include/` to your include path, compile `src/image_utils.c` along with `src/mfft.c` and `src/distance_transform.c` (or point directly at the submodule sources), and link with `-lm`.

> Note: `include/mfft.h`, `src/mfft.c`, `include/distance_transform.h`, and `src/distance_transform.c` are symlinks into `submodules/`. The `Makefile` uses `find -L` to resolve them.

## Usage

Minimal example demonstrating caller-managed buffers, filtering, Otsu thresholding, drawing, and resizing (see [`src/tests/test_image_utils.c`](./src/tests/test_image_utils.c) for more examples):

```c
#include "image_utils.h"

int main(void) {
    uint8_t src_data[5 * 5];
    uint8_t dst_data[5 * 5 * 2];

    ImageMatrix src = {src_data, {5, 5}};
    ImageMatrix dst = {dst_data, {5, 5}};

    // Fill image with a gradient (0..24)
    for (int16_t i = 0; i < IMG_PIXEL_COUNT(src); ++i) {
        src.data[i] = (uint8_t) i;
    }

    // Compute histogram and Otsu binary threshold
    uint32_t histogram[256];
    img_histogram(histogram, src);
    uint8_t thresh = img_compute_otsu_threshold(histogram);
    IMG_THRESHOLD(dst, src, thresh);

    // Apply a 3x3 edge-detection kernel (output shrinks to 3x3 via valid padding)
    img_convolution_filter(&dst, src, img_edge_detect_kernel);

    // Draw a 1px box outline and resize 2x horizontally with nearest-neighbor sampling
    IMG_SET_SIZE(dst, 5, 5);
    IMG_FILL(dst, 0);
    img_draw_box(dst, (ImagePoint){1, 1}, (ImagePoint){3, 3}, 255, 1);

    uint8_t resized_data[10 * 5];
    ImageMatrix resized = {resized_data, {10, 5}};
    img_resize(resized, dst, img_nearest_interpolation);

    return 0;
}
```

## API Reference

### [`include/image_utils.h`](./include/image_utils.h)

Includes `generic_image_utils.h`, `math_utils.h`, `mfft.h`, and `distance_transform.h`.

#### Matrix Types

| Type | Element Type | Definition |
| --- | --- | --- |
| `ImageMatrix` | `uint8_t` | `IMG_MATRIX_TYPEDEF(ImageMatrix, uint8_t)` |
| `ImageMatrixInt8` | `int8_t` | `IMG_MATRIX_TYPEDEF(ImageMatrixInt8, int8_t)` |
| `ImageMatrixInt32` | `int32_t` | `IMG_MATRIX_TYPEDEF(ImageMatrixInt32, int32_t)` |
| `ImageMatrixComplex` | `Vector2f` | `IMG_MATRIX_TYPEDEF(ImageMatrixComplex, Vector2f)` |

#### Built-in 3×3 Convolution Kernels

`static const ImageMatrixInt8` constants:

| Name | Values (row-major 3×3) |
| --- | --- |
| `img_sharpen_kernel` | `{-1, -1, -1, -1, 9, -1, -1, -1, -1}` |
| `img_edge_detect_kernel` | `{-1, -1, -1, -1, 8, -1, -1, -1, -1}` |
| `img_sobel_x_kernel` | `{-1, 0, 1, -2, 0, 2, -1, 0, 1}` |
| `img_sobel_y_kernel` | `{-1, -2, -1, 0, 0, 0, 1, 2, 1}` |
| `img_laplacian_kernel` | `{0, 1, 0, 1, -4, 1, 0, 1, 0}` |

#### Filters (support in-place operation)

- `void img_convolution_filter(ImageMatrix* dst, const ImageMatrix src, const ImageMatrixInt8 kernel)` — valid-padding convolution scaled by `1` and clamped to `[0, UINT8_MAX]`.
- `void img_max_filter(ImageMatrix* dst, const ImageMatrix src, uint16_t block_size)` — separable `block_size × block_size` max filter (dilation); shrinks dimensions by `block_size - 1`.
- `void img_min_filter(ImageMatrix* dst, const ImageMatrix src, uint16_t block_size)` — separable `block_size × block_size` min filter (erosion); shrinks dimensions by `block_size - 1`.
- `void img_median_filter(ImageMatrix* dst, const ImageMatrix src, ImageMatrix window)` — valid-padding median filter using caller-provided `window` buffer and `QUICK_SELECT`.

#### Interpolation Methods

- `typedef uint8_t (*ImageInterpolation)(const ImageMatrix mat, Vector2f position)`
- `uint8_t img_nearest_interpolation(const ImageMatrix mat, Vector2f position)`
- `uint8_t img_bilinear_interpolation(const ImageMatrix mat, Vector2f position)`
- `uint8_t img_bicubic_interpolation(const ImageMatrix mat, Vector2f position)` — falls back to bilinear interpolation within the outer border where a 4×4 neighborhood does not fit.

#### Geometric Transformations

- `void img_resize(ImageMatrix dst, const ImageMatrix src, ImageInterpolation interpolation)`
- `void img_rotate(ImageMatrix dst, const ImageMatrix src, Vector2f rotation, uint8_t bg_fill, ImageInterpolation interpolation)` — `rotation` encodes `(cos θ, sin θ)`.
- `void img_affine_transform(ImageMatrix dst, const ImageMatrix src, Matrix2f transform, uint8_t bg_fill, ImageInterpolation interpolation)` — centered 2×2 transform (requires non-NaN matrix with non-zero determinant); out-of-bounds pixels are filled with `bg_fill`.

#### Histogram & Thresholding

- `void img_histogram(uint32_t histogram[256], const ImageMatrix mat)`
- `uint8_t img_compute_otsu_threshold(const uint32_t histogram[256])`

#### Drawing Utilities

- `void img_draw_line(ImageMatrix mat, ImagePoint from, ImagePoint to, uint8_t color, uint8_t width)` — Bresenham's line algorithm.
- `void img_draw_box(ImageMatrix mat, ImagePoint from, ImagePoint to, uint8_t color, uint8_t width)`
- `void img_draw_polygon(ImageMatrix mat, const ImagePoint* vertices, uint8_t len, uint8_t color, uint8_t width)`
- `void img_draw_regular_polygon(ImageMatrix mat, ImagePoint center, Vector2f center_to_vertex, uint8_t order, uint8_t color, uint8_t width)`

#### Domain Transforms

- `void img_hough_line_transform(ImageMatrixInt32 dst, const ImageMatrix src)` — accumulates angle/radius votes into `dst` and normalizes `dst` in-place via `IMG_NORMALIZE`.
- `static inline void img_fast_fourier_transform(ImageMatrixComplex mat, bool inverse)` — wraps `fft_2d` from `mfft.h`.
- `static inline void img_manhattan_distance_transform(ImageMatrixInt32 mat)` — wraps `manhattan_distance_transform_2d` from `distance_transform.h`.
- `static inline void img_square_distance_transform(ImageMatrixInt32 mat)` — wraps `square_distance_transform_2d` from `distance_transform.h`. **Requires the backing buffer to be allocated with size `(x_len + 1) * (y_len + 1)`.**

#### Format Conversions & I/O

- `void img_convert_from_rgb888(ImageMatrix dst, const uint8_t* src)` — converts packed RGB888 bytes to grayscale using `(R + G + B) / 3`.
- `int img_save_to_pgm(ImageMatrix image, const char* file_name)` — writes binary PGM (`P5`); returns `0` on success, `-1` if `fopen` fails, or `ferror(pgm_file)` on write error.

---

### [`include/generic_image_utils.h`](./include/generic_image_utils.h)

Includes `generic_utils.h`. Provides `ImagePoint` (`int16_t x, y`), `IMG_MATRIX_TYPEDEF(NAME, TYPE)`, and type-generic image macros:

- **Access & validation:** `PIXEL(MAT, ROW, COL)`, `FOR_EACH_NESTED_PIXEL(MAT, LEVEL)`, `FOR_EACH_PIXEL(MAT)`, `IMG_IS_VALID(MAT)`, `IMG_CHECK_BOUNDS(MAT, ROW, COL, OFFSET)`, `IMG_PIXEL_COUNT(MAT)`, `IMG_SET_SIZE(DST, N_COLS, N_ROWS)`
- **Copy, fill & statistics:** `IMG_COPY(DST, SRC)`, `IMG_FILL(MAT, VAL)`, `IMG_PIXEL_SUM(SUM, MAT)`, `IMG_PIXEL_MAX(MAX_VAL, MAT)`, `IMG_PIXEL_MIN(MIN_VAL, MAT)`, `IMG_PIXEL_LATCH_INDEX(VAL, ROW, COL, COMP, MAT)`, `IMG_PIXEL_AVERAGE(AVG, MAT)`
- **Filters & intensity:** `IMG_PIXEL_WEIGHTED_SUM(SUM, KERNEL, MAT, ROW, COL)`, `IMG_VALID_PADDING(DST, SRC, KERNEL)`, `IMG_CONVOLUTION(DST, SRC, KERNEL, SCALE, CLAMP_MIN, CLAMP_MAX)`, `IMG_REDUCE_FILTER(DST, SRC, BLOCK_SIZE, REDUCE_FUNC)`, `IMG_THRESHOLD(DST, SRC, THRESH)`, `IMG_NORMALIZE_RANGE(DST, SRC, MIN, MAX)`, `IMG_NORMALIZE(DST, SRC)`
- **Region & orientation:** `IMG_CROP(DST, SRC, TOP_LEFT)` (sets `DST` size to `0, 0` if out of bounds), `IMG_PASTE(DST, SRC, TOP_LEFT)` (no-op if out of bounds), `IMG_FLIP_INPLACE(MAT, F_ROW, F_COL)`, `IMG_FLIP(DST, SRC, F_ROW, F_COL)`, `IMG_VFLIP(DST, SRC)`, `IMG_HFLIP(DST, SRC)`, `IMG_TRANSPOSE(DST, SRC)` (square images only; sets `DST` size to `0, 0` otherwise)

---

### [`include/generic_utils.h`](./include/generic_utils.h)

Header-only utility macros (includes `<stdint.h>`):

- **Numeric:** `SGN(X)`, `ABS(X)`, `SQR(X)`, `CUBE(X)`, `MAX(X, Y)`, `MIN(X, Y)`, `CLAMP(X, MIN, MAX)`
- **Type & bitwise:** `IS_SIGNED(Type)`, `IS_POWER_OF_TWO(X)`
- **In-place operations:** `SWAP(X, Y)` (byte-wise swap), `QUICK_SELECT(ARRAY, LEN, K)`

---

### [`include/math_utils.h`](./include/math_utils.h)

Header-only 2D single-precision math utilities (includes `<stdbool.h>`, `<stdint.h>`, `<complex.h>`, `<math.h>`):

- **Constants (`static const float`):** `M_E_F`, `M_LOG2E_F`, `M_LOG10E_F`, `M_LN2_F`, `M_LN10_F`, `M_PI_F`, `M_PI_2_F`, `M_PI_4_F`, `M_1_PI_F`, `M_2_PI_F`, `M_2_SQRTPI_F`, `M_SQRT2_F`, `M_SQRT1_2_F`
- **Types:** `Vector2f` (`union { float xy[2]; float complex z; }`), `Matrix2f` (`union { float data[4]; Vector2f rows[2]; }`)
- **Scalar:** `inv_sqrtf(float x)`
- **Vector (`Vector2f`):** `v2f_is_nan`, `v2f_multiply`, `v2f_dot`, `v2f_cross`, `v2f_norm_l1`, `v2f_norm_sqr`, `v2f_normalize`, `v2f_distance_sqr`, `v2f_distance`
- **Matrix (`Matrix2f`):** `m2f_transform`, `m2f_is_zero`, `m2f_is_nan`, `m2f_determinant`, `m2f_transpose`, `m2f_scale`, `m2f_inverse`, `m2f_multiply`

---

### Submodule Headers

- [`include/mfft.h`](./include/mfft.h) → `submodules/mfft/mfft.h` (provides `fft_2d`)
- [`include/distance_transform.h`](./include/distance_transform.h) → `submodules/distance_transform/distance_transform.h` (provides `manhattan_distance_transform_2d`, `square_distance_transform_2d`)

## Project Structure

| Path | Purpose |
| --- | --- |
| `include/image_utils.h` | Primary public API: matrix typedefs, built-in kernels, filters, transforms, drawing, and I/O |
| `include/generic_image_utils.h` | `ImagePoint`, `IMG_MATRIX_TYPEDEF`, and type-generic image manipulation macros |
| `include/generic_utils.h` | Generic numeric, bitwise, `SWAP`, and `QUICK_SELECT` macros |
| `include/math_utils.h` | Float math constants, `Vector2f` / `Matrix2f` types, `inv_sqrtf`, and 2D vector/matrix helpers |
| `include/mfft.h`, `src/mfft.c` | Symlinks to `submodules/mfft` |
| `include/distance_transform.h`, `src/distance_transform.c` | Symlinks to `submodules/distance_transform` |
| `src/image_utils.c` | Implementation of image filters, interpolation, transforms, Otsu, drawing, Hough, and PGM/RGB888 helpers |
| `include/tests/test_micro_image_utils.h` | Top-level test runner declaration (`test_micro_image_utils`) |
| `include/tests/test_utils.h` | Minimal unit test macros (`test_success`, `test_assert`, `test_run`) |
| `src/tests/test_generic_utils.c` | Unit tests for `generic_utils.h` |
| `src/tests/test_math_utils.c` | Unit tests for `math_utils.h` |
| `src/tests/test_image_utils.c` | Unit tests for `generic_image_utils.h` and `image_utils.h` |
| `test.c` | Test executable entry point calling `test_micro_image_utils()` |
| `Makefile` | Builds `./build/test` with C99 strict warnings and `-lm` |
| `.gitmodules` | Declares `submodules/mfft` and `submodules/distance_transform` |
| `submodules/mfft/` | Git submodule: [`wzli/mfft`](https://github.com/wzli/mfft) |
| `submodules/distance_transform/` | Git submodule: [`wzli/distance_transform`](https://github.com/wzli/distance_transform) |
| `LICENSE` | MIT License |

## Limitations

- Single-threaded.
- Does not use processor-specific optimizations beyond what the compiler emits.
- Does not include image (de)compression utilities (e.g., JPEG, PNG).
- Most functions assume single-channel `uint8_t` data (manual channel separation is required for multi-channel images).

## Related Repositories

- [`wzli/mfft`](https://github.com/wzli/mfft) — minimalist, portable Fast Fourier Transform for small applications (bundled submodule)
- [`wzli/distance_transform`](https://github.com/wzli/distance_transform) — in-place 2D distance transform for embedded systems without dynamic memory allocation (bundled submodule)
- [`wzli/CodeMapLocalization`](https://github.com/wzli/CodeMapLocalization) — related repository by the same author

## License

This project is licensed under the [MIT License](./LICENSE).
