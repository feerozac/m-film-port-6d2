/* wcopytest: fos_wcopy (../fos_wcopy.h) against memcpy, for every alignment of the destination and
 * every length up to a few words past the unrolled loops, and one as long as a RAW's chunk. Nothing
 * may be written before the destination or after its end, and nothing read past the source's last
 * word (the sanitizer build tells).   ./out/wcopytest */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../fos_wcopy.h"

static int check(int align, int n)
{
    int words = (n + 3) / 4;
    uint32_t *src = calloc((size_t) words + 1, 4);
    uint8_t *dst = malloc((size_t) n + 16), *want = malloc((size_t) n + 16);
    if (!src || !dst || !want) { fprintf(stderr, "no memory\n"); exit(1); }
    for (int i = 0; i < words * 4; i++) ((uint8_t *) src)[i] = (uint8_t) (i * 131 + n + 7 * align + 1);
    memset(dst, 0xA5, (size_t) n + 16);
    memset(want, 0xA5, (size_t) n + 16);
    uint8_t *d = dst + 4 + align;       /* malloc's block is word-aligned: align is the destination's */
    memcpy(want + 4 + align, src, (size_t) n);
    fos_wcopy(d, src, n);
    int ok = !memcmp(dst, want, (size_t) n + 16);
    if (!ok) fprintf(stderr, "wcopy differs: %d bytes to a destination %d past a boundary\n", n, align);
    free(src); free(dst); free(want);
    return ok;
}

int main()
{
    int ok = 1;
    for (int align = 0; align < 4; align++)
    {
        for (int n = 0; n <= 100; n++) ok &= check(align, n);
        for (int n = 192 * 1024 - 5; n <= 192 * 1024 + 5; n++) ok &= check(align, n);
    }
    printf("wcopy == memcpy: %s\n", ok ? "yes" : "NO");
    return !ok;
}
