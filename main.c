#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
} Color;

Color color_from_HSV(float hue, float saturation, float value)
{
    Color color = { 0, 0, 0, 255 };

    // Red channel
    float k = fmodf((5.0f + hue/60.0f), 6);
    float t = 4.0f - k;
    k = (t < k)? t : k;
    k = (k < 1)? k : 1;
    k = (k > 0)? k : 0;
    color.r = (unsigned char)((value - value*saturation*k)*255.0f);

    // Green channel
    k = fmodf((3.0f + hue/60.0f), 6);
    t = 4.0f - k;
    k = (t < k)? t : k;
    k = (k < 1)? k : 1;
    k = (k > 0)? k : 0;
    color.g = (unsigned char)((value - value*saturation*k)*255.0f);

    // Blue channel
    k = fmodf((1.0f + hue/60.0f), 6);
    t = 4.0f - k;
    k = (t < k)? t : k;
    k = (k < 1)? k : 1;
    k = (k > 0)? k : 0;
    color.b = (unsigned char)((value - value*saturation*k)*255.0f);

    return color;
}

float lerp(float a, float b, float v)
{
    return (b - a)*v + a;
}

Color lerp_color(Color a, Color b, float v)
{
    return (Color) {
        .r = lerp(a.r, b.r, v),
        .g = lerp(a.g, b.g, v),
        .b = lerp(a.b, b.b, v),
        .a = lerp(a.a, b.a, v),
    };
}

Color plasma_color(float value)
{
    //     0   1   2   3   4   5   6   7
    //   |...|...|...|...|...|...|...|...|
    //  0.0                             1.0

    static Color lut[8] = {
        { 13,   8, 135, 255 },
        { 84,   2, 163, 255 },
        { 139, 10, 165, 255 },
        { 185, 50, 137, 255 },
        { 219, 92, 104, 255 },
        { 244, 136, 73, 255 },
        { 254, 188, 43, 255 },
        { 240, 249, 33, 255 },
    };

    if (value == 1.0f) return lut[7];

    float scaled = 7.0f*value;
    int idx0 = (int)scaled;
    int idx1 = idx0 + 1;
    float v = scaled - (float)idx0;
    return lerp_color(lut[idx0], lut[idx1], v);
}

Color viridis_color(float value)
{
    //     0   1   2   3   4   5   6   7
    //   |...|...|...|...|...|...|...|...|
    //  0.0                             1.0

    static Color lut[8] = {
        { 68, 1, 84, 255 },
        { 70, 50, 127, 255 },
        { 54, 92, 141, 255 },
        { 39, 127, 142, 255 },
        { 31, 161, 135, 255 },
        { 74, 194, 109, 255 },
        { 159, 218, 58, 255 },
        { 253, 231, 37, 255 },
    };

    if (value == 1.0f) return lut[7];

    float scaled = 7.0f*value;
    int idx0 = (int)scaled;
    int idx1 = idx0 + 1;
    float v = scaled - (float)idx0;
    return lerp_color(lut[idx0], lut[idx1], v);
}

#define EPSILON 0.0001
bool almost_equal(float a, float b)
{
    return fabsf(a - b) < EPSILON;
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: %s 0|1|2|3 outfile.png\n", argv[0]);
        return 1;
    }

    const char *file_name = argv[2];
    int width  = 300;
    int height = 400;
    int comp   = 4; // RGBA
    int stride = 0;
    void *data = malloc(width * height * sizeof(int));

    switch (atoi(argv[1])) {
    case 0: {
        for (int i = 0; i < height; i++) {
            for (int j = 0; j < width; j++) {
                int a = (i / 50) % 2;
                int b = (j / 50) % 2;
                int color = ((a + b) % 2 == 0) ? 0xff000000 : 0xffffffff;
                ((int*)(data))[i * width + j] = color;
            }
        }
    } break;
    case 1: {
        for (int i = 0; i < height; i++) {
            for (int j = 0; j < width; j++) {
                float nx = (float)j/width;
                float ny = (float)i/height;
                unsigned char r = (unsigned char)(255 * nx);
                unsigned char g = (unsigned char)(255 * ny);
                ((int*)(data))[i * width + j] = (0xff << 24) | (0x00 << 16) | (g << 8) | r;
            }
        }
    } break;
    case 2: {
        for (int i = 0; i < height; i++) {
            for (int j = 0; j < width; j++) {
                float norm = (float)i/height;
                float lognorm = logf(norm);
                float max_log = logf(1.0/height);
                float color_val = lognorm/max_log;
                // Color color = color_from_HSV(norm * 285.0, 1.0, 1.0);
                // Color color = plasma_color(norm * 285.0, 1.0, 1.0);
                // Color color = viridis_color(1.0 - norm);
                Color color = plasma_color(1.0 - norm);
                if ((i == 0  ||
                     i == 1  ||
                     i == 2  ||
                     i == 80 ||
                     i == 81 ||
                     i == 82 ||
                     i == 160 ||
                     i == 161 ||
                     i == 162 ||
                     i == 240 ||
                     i == 241 ||
                     i == 242 ||
                     i == 320 ||
                     i == 321 ||
                     i == 322 ||
                     i == height - 3 ||
                     i == height - 2 ||
                     i == height - 1) && j < 10) color = (Color){0,0,0,0};
                unsigned char r = color.r;
                unsigned char g = color.g;
                unsigned char b = color.b;
                ((int*)(data))[i * width + j] = (0xff << 24) | (b << 16) | (g << 8) | r;
            }
        }
    } break;
    case 3: {
        for (int i = 0; i < height; i++) {
            for (int j = 0; j < width; j++) {
                float nx = (float)j/width;
                float ny = (float)i/height;
                nx = sinf(nx * M_PI * width / height - M_PI / 8.0);
                ny = sinf(ny * M_PI);
                Color color = color_from_HSV(((nx + ny) * 0.5) * 360.0, 1.0, 1.0);
                unsigned char r = color.r;
                unsigned char g = color.g;
                unsigned char b = color.b;
                ((int*)(data))[i * width + j] = (0xff << 24) | (b << 16) | (g << 8) | r;
            }
        }
    } break;
    default:
        fprintf(stderr, "no such case %d\n", atoi(argv[1]));
        return 1;
    }

    if (stbi_write_png(file_name, width, height, comp, data, stride)) {
        printf("successfully wrote %s\n", file_name);
    } else {
        fprintf(stderr, "failed to write %s\n", file_name);
        return 1;
    }

    free(data);

    return 0;
}
