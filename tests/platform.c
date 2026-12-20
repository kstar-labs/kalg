/* SPDX-License-Identifier: MIT */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

extern int kalg_test_main(void);

static int g_fail_after = -1;
static int g_live_blocks;

static int should_fail(void)
{
    if (g_fail_after < 0)
        return 0;
    if (g_fail_after == 0) {
        g_fail_after = -1;
        return 1;
    }
    g_fail_after--;
    return 0;
}

void host_printf(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
}

void kalg_test_fail_after(int calls)
{
    g_fail_after = calls;
}

int kalg_test_live_blocks(void)
{
    return g_live_blocks;
}

void *kalg_test_alloc(void *ctx, size_t size, size_t align)
{
    void *ptr;

    (void)ctx;
    (void)align;
    if (should_fail())
        return NULL;
    ptr = malloc(size);
    if (ptr != NULL)
        g_live_blocks++;
    return ptr;
}

void kalg_test_free(void *ctx, void *ptr, size_t size, size_t align)
{
    (void)ctx;
    (void)size;
    (void)align;
    if (ptr == NULL)
        return;
    g_live_blocks--;
    free(ptr);
}

int main(void)
{
    return kalg_test_main();
}
