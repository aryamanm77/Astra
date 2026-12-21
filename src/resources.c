#include "scene.h"
#include <stdio.h>
#include <string.h>

static unsigned char *read_data(const char *name, int *size) {
    int length = 0;
    const unsigned char *asset = embedded_asset(name, &length);
    if (asset && length > 0) {
        unsigned char *copy = MemAlloc((unsigned int)length + 1);
        if (!copy) { *size = 0; return NULL; }
        memcpy(copy, asset, length);
        copy[length] = 0;
        *size = length;
        return copy;
    }
    FILE *file = fopen(name, "rb");
    if (!file) { *size = 0; return NULL; }
    if (fseek(file, 0, SEEK_END) != 0) { fclose(file); *size = 0; return NULL; }
    long n = ftell(file);
    if (n < 0 || n > 100000000 || fseek(file, 0, SEEK_SET) != 0) { fclose(file); *size = 0; return NULL; }
    unsigned char *copy = MemAlloc((unsigned int)n + 1);
    if (!copy) { fclose(file); *size = 0; return NULL; }
    size_t got = fread(copy, 1, (size_t)n, file);
    fclose(file);
    if (got != (size_t)n) { MemFree(copy); *size = 0; return NULL; }
    copy[n] = 0;
    *size = (int)n;
    return copy;
}
static char *read_text(const char *name) { int size; return (char *)read_data(name, &size); }
void install_embedded_assets(void) {
#ifdef _WIN32
    SetLoadFileDataCallback(read_data);
    SetLoadFileTextCallback(read_text);
#endif
}
