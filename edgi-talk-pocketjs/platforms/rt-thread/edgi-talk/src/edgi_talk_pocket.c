#include "pocket/edgi_talk_pocket.h"

#include <rtdevice.h>
#include <rtthread.h>

#include "drv_touch.h"

#define EDGI_TALK_WIDTH 480U
#define EDGI_TALK_HEIGHT 800U
#define EDGI_TALK_STRIDE (EDGI_TALK_WIDTH * 2U)
#define EDGI_TALK_FRAMEBUFFER_BYTES (EDGI_TALK_STRIDE * EDGI_TALK_HEIGHT)

const pocket_compiled_profile *pocket_edgi_talk_compiled_profile(void)
{
    return &pocket_profile;
}

/* Exported by the Edgi-Talk BSP LCD driver. The BSP performs the MIPI-DSI
 * transfer and any cache/DMA handling behind this synchronous call. */
extern void lcd_flush_rgb565_area(const void *pixels, uint32_t x, uint32_t y,
                                  uint32_t width, uint32_t height,
                                  uint32_t src_stride, rt_bool_t present);

struct pocket_edgi_talk {
    pocket_runtime *runtime;
    pocket_guest_quickjs *guest;
    const uint8_t *bundle;
    size_t bundle_length;
    uint8_t *framebuffer;
    pocket_rect acquired;
    pocket_surface surface;
    pocket_target target;
    rt_int16_t touch_x;
    rt_int16_t touch_y;
};

static void *rt_aligned_alloc(size_t size, size_t alignment)
{
    /* RT-Thread heap blocks are suitable for the SDK's normal alignments. */
    (void)alignment;
    return rt_malloc(size ? size : 1U);
}

void *pocket_host_alloc(size_t size, size_t alignment)
{
    return rt_aligned_alloc(size, alignment);
}

void *pocket_host_realloc(void *pointer, size_t old_size, size_t alignment,
                          size_t new_size)
{
    void *next = rt_aligned_alloc(new_size, alignment);
    if (next == RT_NULL)
        return RT_NULL;
    if (pointer != RT_NULL)
    {
        rt_memcpy(next, pointer, old_size < new_size ? old_size : new_size);
        rt_free(pointer);
    }
    return next;
}

void pocket_host_free(void *pointer, size_t size, size_t alignment)
{
    (void)size;
    (void)alignment;
    if (pointer != RT_NULL)
        rt_free(pointer);
}

void pocket_host_panic(const char *message, size_t length)
{
    rt_kprintf("PocketJS panic: %.*s\n", (int)length, message ? message : "");
    rt_hw_cpu_shutdown();
    for (;;) {}
}

void pocket_host_log(int32_t level, const char *message, size_t length)
{
    rt_kprintf("PocketJS[%d]: %.*s\n", (int)level, (int)length,
               message ? message : "");
}

void pocket_host_boot_stage(int32_t stage)
{
    rt_kprintf("PocketJS boot stage %d\n", (int)stage);
}

static int32_t package_length(void *context, size_t *out)
{
    pocket_edgi_talk *host = context;
    *out = host->bundle_length;
    return POCKET_STATUS_OK;
}

static int32_t package_all(void *context, const uint8_t **out, size_t *length)
{
    pocket_edgi_talk *host = context;
    *out = host->bundle;
    *length = host->bundle_length;
    return POCKET_STATUS_OK;
}

static int32_t package_range(void *context, size_t offset, uint8_t *buffer,
                             size_t capacity, size_t *read)
{
    pocket_edgi_talk *host = context;
    size_t remaining;
    if (offset > host->bundle_length)
        return POCKET_STATUS_INVALID;
    remaining = host->bundle_length - offset;
    *read = remaining < capacity ? remaining : capacity;
    if (*read)
        rt_memcpy(buffer, host->bundle + offset, *read);
    return POCKET_STATUS_OK;
}

static int32_t display_descriptor(void *context, pocket_display_descriptor *out)
{
    (void)context;
    rt_memset(out, 0, sizeof(*out));
    out->struct_size = sizeof(*out);
    out->role = POCKET_DISPLAY_ROLE_PRIMARY;
    out->width = EDGI_TALK_WIDTH;
    out->height = EDGI_TALK_HEIGHT;
    out->pixel_format = POCKET_PIXEL_FORMAT_RGB565;
    out->stride_bytes = EDGI_TALK_STRIDE;
    out->target_kind = POCKET_TARGET_CPU_VISIBLE;
    out->refresh_width = 1U;
    out->refresh_height = 1U;
    out->window_x_alignment = 1U;
    out->window_y_alignment = 1U;
    out->vsync_source = POCKET_VSYNC_NONE;
    out->buffer_count = 1U;
    return POCKET_STATUS_OK;
}

static int32_t display_acquire(void *context, const pocket_rect *region,
                               pocket_target *out)
{
    pocket_edgi_talk *host = context;
    size_t offset;
    if (!region || region->x + region->width > EDGI_TALK_WIDTH ||
        region->y + region->height > EDGI_TALK_HEIGHT)
        return POCKET_STATUS_INVALID;

    host->acquired = *region;
    offset = (size_t)region->y * EDGI_TALK_STRIDE + (size_t)region->x * 2U;
    host->surface = (pocket_surface){
        sizeof(host->surface), host->framebuffer + offset,
        EDGI_TALK_FRAMEBUFFER_BYTES - offset, region, EDGI_TALK_STRIDE,
        POCKET_PIXEL_FORMAT_RGB565};
    host->target = (pocket_target){
        sizeof(host->target), POCKET_TARGET_CPU_VISIBLE, &host->acquired,
        POCKET_PIXEL_FORMAT_RGB565, &host->surface, 0};
    *out = host->target;
    return POCKET_STATUS_OK;
}

static int32_t display_flush(void *context, const pocket_rect *regions,
                             size_t count, uint64_t *token)
{
    pocket_edgi_talk *host = context;
    size_t i;
    if (!regions || count == 0U)
        return POCKET_STATUS_INVALID;
    for (i = 0; i < count; ++i)
    {
        const pocket_rect *r = &regions[i];
        const uint8_t *pixels = host->framebuffer +
            (size_t)r->y * EDGI_TALK_STRIDE + (size_t)r->x * 2U;
        lcd_flush_rgb565_area(pixels, r->x, r->y, r->width, r->height,
                              EDGI_TALK_WIDTH, i + 1U == count ? RT_TRUE : RT_FALSE);
    }
    *token = 1U;
    return POCKET_STATUS_OK;
}

static int32_t display_wait(void *context, uint64_t token)
{
    (void)context;
    (void)token;
    return POCKET_STATUS_OK;
}

static uint32_t input_classes(void *context)
{
    (void)context;
    return POCKET_INPUT_CLASS_POINTER | POCKET_INPUT_CLASS_CONTACT;
}

static int32_t input_poll(void *context, pocket_input_frame_builder *builder)
{
    pocket_edgi_talk *host = context;
    pocket_pointer pointer = {0};
    pocket_input_frame frame = {0};
    rt_bool_t pressed = (ST7102_get_single_touch(&host->touch_x, &host->touch_y) == RT_EOK);
    pointer.struct_size = sizeof(pointer);
    pointer.surface = 0;
    pointer.x = (float)host->touch_x;
    pointer.y = (float)host->touch_y;
    pointer.buttons = pressed ? 1U : 0U;
    frame.struct_size = sizeof(frame);
    frame.pointer = &pointer;
    frame.scroll[0] = 0.0f;
    frame.scroll[1] = 0.0f;
    return builder->append(builder->context, &frame);
}

static const pocket_package_source_v1 PACKAGE = {
    sizeof(PACKAGE), package_length, package_all, package_range, NULL, NULL};
static const pocket_display_output_v1 DISPLAY = {
    sizeof(DISPLAY), display_descriptor, display_acquire, display_flush,
    display_wait, NULL, NULL, NULL, NULL};
static const pocket_input_source_v1 INPUT = {
    sizeof(INPUT), input_classes, input_poll};

pocket_edgi_talk *pocket_edgi_talk_start(const pocket_edgi_talk_config *config)
{
    pocket_edgi_talk *host;
    pocket_runtime_config runtime_config = {0};
    int32_t status;
    if (!config || config->struct_size < sizeof(*config) || !config->bundle ||
        !config->bundle_length || !config->profile || !config->profile_hash)
        return RT_NULL;
    /* The Edgi-Talk LVGL port initializes and registers ST7102 before the
     * PocketJS thread starts. Re-registering it returns -255 and makes the
     * runtime reject the input source as MissingInput. Reuse that device. */
    host = rt_calloc(1, sizeof(*host));
    if (!host)
        return RT_NULL;
    host->bundle = config->bundle;
    host->bundle_length = config->bundle_length;
    host->framebuffer = rt_calloc(1, EDGI_TALK_FRAMEBUFFER_BYTES);
    if (!host->framebuffer)
        goto failed;
    runtime_config.struct_size = sizeof(runtime_config);
    rt_memcpy(runtime_config.profile_hash, config->profile_hash,
              sizeof(runtime_config.profile_hash));
    runtime_config.host_abi = POCKET_BINDING_GENERATION;
    runtime_config.tick_hz = config->tick_hz ? config->tick_hz : config->profile->tick_hz;
    runtime_config.heap_limit = config->heap_limit;
    runtime_config.frame_buffer_budget = config->frame_buffer_budget;
    runtime_config.profile = config->profile;
    host->runtime = pocket_runtime_create(&runtime_config);
    if (!host->runtime)
        goto failed;
    host->guest = pocket_guest_quickjs_create(POCKET_QJS_CANONICAL);
    if (!host->guest)
        goto failed;
    status = pocket_runtime_set_guest(host->runtime, pocket_guest_quickjs_vtable(), host->guest);
    if (status != POCKET_STATUS_OK) { rt_kprintf("PocketJS: set guest failed (%ld)\n", (long)status); goto failed; }
    status = pocket_runtime_set_package_source(host->runtime, &PACKAGE, host);
    if (status != POCKET_STATUS_OK) { rt_kprintf("PocketJS: set package failed (%ld)\n", (long)status); goto failed; }
    status = pocket_runtime_add_display(host->runtime, &DISPLAY, host, POCKET_RENDERER_SOFTWARE);
    if (status != POCKET_STATUS_OK) { rt_kprintf("PocketJS: add display failed (%ld)\n", (long)status); goto failed; }
    status = pocket_runtime_add_input_source(host->runtime, &INPUT, host);
    if (status != POCKET_STATUS_OK) { rt_kprintf("PocketJS: add input failed (%ld)\n", (long)status); goto failed; }
    status = pocket_runtime_boot(host->runtime);
    if (status != POCKET_STATUS_OK)
    {
        const char *error = pocket_guest_quickjs_error(host->guest);
        rt_kprintf("PocketJS: boot status (%ld), guest error=%s\n", (long)status,
                   error && error[0] ? error : "<empty>");
        goto failed;
    }
    return host;
failed:
    pocket_edgi_talk_stop(host);
    return RT_NULL;
}

int32_t pocket_edgi_talk_tick(pocket_edgi_talk *host)
{
    return host && host->runtime ? pocket_runtime_tick(host->runtime) : POCKET_STATUS_INVALID;
}

void pocket_edgi_talk_stop(pocket_edgi_talk *host)
{
    if (!host)
        return;
    if (host->runtime)
        pocket_runtime_destroy(host->runtime);
    if (host->guest)
        pocket_guest_quickjs_destroy(host->guest);
    if (host->framebuffer)
        rt_free(host->framebuffer);
    rt_free(host);
}
