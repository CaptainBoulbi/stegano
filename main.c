#include <stdio.h>
#include <stdlib.h>

typedef struct File {
    unsigned char* data;
    long int len;
} File;

void file_free(File file)
{
    free(file.data);
}

void write_entire_file(File file, const char* filename)
{
    FILE *f = fopen(filename, "w");
    fwrite(file.data, file.len, 1, f);
    fclose(f);
}

void dump_data(char *data, int len, char *filename)
{
    File f = {
        .data = data,
        .len = len,
    };
    write_entire_file(f, filename);
}

#define STB_IMAGE_IMPLEMENTATION
#include "lib/stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "lib/stb_image_write.h"

int bit_get(char data, int pos)
{
    int value = (data & (1 << pos)) >> pos;
    return value;
}

int bit_set(char *data, int pos, int value)
{
    if (value) {
        *data = (*data | (1 << pos));
    } else {
        *data = (*data & ~(1 << pos));
    }
    return value;
}

int bit_toggle(char *data, int pos)
{
    *data = (*data ^ (1 << pos));

    int value = (*data & (1 << pos)) >> pos;
    return value;
}

int encode(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    const char *input_filename = "input.png";
    const char *message = "Salue, moi c'est courgette\0";
    const int message_len = strlen(message) + /*include \0*/ 1;

    // ... x = width, y = height, n = # 8-bit components per pixel ...
    // ... replace '0' with '1'..'4' to force that many components per pixel
    // ... but 'n' will always be the number that it would have been if you said 0

    int x, y, n_comp;
    unsigned char *img_data = stbi_load(input_filename, &x, &y, &n_comp, 0);
    if (!img_data) {
        printf("ERR stbi_load return null, good luck\n");
        return 1;
    }

    dump_data(img_data, x*y*n_comp, "before.bin");

    printf("msg_len: %d, msg: %.*s\n", message_len, message_len, message);
    printf("x: %d, y: %d, n: %d\n", x, y, n_comp);

    int pixels_data = ceil((float)(message_len*8)/(float)n_comp);
    printf("data len: %d\n", pixels_data);

    int msg_count = 0;

    for (int pixel = 0; pixel < pixels_data; pixel++) {
        // printf("%d: ", pixel);
        for (int comp = 0; comp < n_comp; comp++) {
            char *data = &img_data[pixel*n_comp+comp];
            // bit differe
            // printf("[c%d] %d ", n_comp, (int)(*data));
            if (*data%2 != bit_get(message[msg_count/8], msg_count%8)) {
                // printf("bit differe ");
                // bit_toggle(data, msg_count%8);
                (*data)++;
            }
            msg_count++;
        }
        // printf("\n");
    }

    dump_data(img_data, x*y*n_comp, "after.bin");
    stbi_write_png("output.png", x, y, n_comp, img_data, x*n_comp);

    stbi_image_free(img_data);

    return 0;
}

int decode(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    const char *input_filename = "output.png";

    int x, y, n_comp;
    unsigned char *img_data = stbi_load(input_filename, &x, &y, &n_comp, 0);
    if (!img_data) {
        printf("ERR stbi_load return null, good luck\n");
        return 1;
    }

    printf("x: %d, y: %d, n: %d\n", x, y, n_comp);

    int pixels_data = x*y;

    File msg_f = {0};
    printf("allocating: %d\n", (int)ceil((pixels_data*n_comp)/8));
    msg_f.data = malloc((int)ceil((pixels_data*n_comp)/8));
    msg_f.len = 0;
    int msg_bit_count = 0;

    for (int pixel = 0; pixel < pixels_data; pixel++) {
        // printf("%d: ", pixel);
        for (int comp = 0; comp < n_comp; comp++) {
            char data = img_data[pixel*n_comp+comp];
            // bit differe
            // for (int i = 0; i < 8; i++) {
            // printf("[c%d] %d ", n_comp, data);
            // printf("bit: %d, len: %d\n", msg_bit_count%8, msg_f.len);
                bit_set(&msg_f.data[msg_f.len], msg_bit_count%8, bit_get(data, 0));
            // }
            msg_bit_count++;
            msg_f.len = msg_bit_count / 8;
            // printf("[c%d] %d ", n_comp, data);
            // printf("\n");
            // if (msg_f.len >= 30) goto sortir;
        }
        // printf("\n");
    }
sortir:

    write_entire_file(msg_f, "message.txt");
    file_free(msg_f);

    return 0;
}

int main(int argc, char *argv[])
{
    if (argc <= 1) return 1;
    if (strcmp(argv[1], "encode") == 0) return encode(argc, argv);
    if (strcmp(argv[1], "decode") == 0) return decode(argc, argv);
}
