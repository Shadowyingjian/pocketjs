#include <stdint.h>

#include <rtthread.h>

#include "pocket/edgi_talk_pocket.h"

/* QuickJS-NG's RTOS allocator hook is named after FreeRTOS. Keep the guest
 * component independent of FreeRTOS by routing those two hooks to RT-Thread. */
void *pvPortMalloc(size_t size)
{
    return rt_malloc(size);
}

void vPortFree(void *pointer)
{
    rt_free(pointer);
}

extern const uint8_t pocketjs_bundle_data[];
extern const uint32_t pocketjs_bundle_size;

static pocket_edgi_talk *s_pocket;

/* Keep the QuickJS bootstrap stack out of RT-Thread's general heap. The
 * Edgi-Talk heap is also used by the 480x800 framebuffer and the QuickJS
 * allocator; sharing it with a large dynamically allocated thread stack made
 * the bootstrap path fragile. gfx_mem is external RAM reserved for display
 * buffers and has enough remaining capacity for this dedicated stack. */
static struct rt_thread s_pocketjs_thread;
static rt_uint8_t s_pocketjs_stack[512U * 1024U]
    __attribute__((section(".cy_gpu_buf"), aligned(8)));

static void pocketjs_thread_entry(void *parameter)
{
    const pocket_compiled_profile *compiled = pocket_edgi_talk_compiled_profile();
    pocket_edgi_talk_config config = {0};
    int32_t status;

    (void)parameter;
    rt_thread_mdelay(500);

    config.struct_size = sizeof(config);
    config.bundle = pocketjs_bundle_data;
    config.bundle_length = pocketjs_bundle_size;
    config.profile = compiled->facts;
    config.profile_hash = compiled->profile_hash;
    config.heap_limit = 2U * 1024U * 1024U;
    config.frame_buffer_budget = 480U * 800U * 2U;
    config.tick_hz = compiled->tick_hz;

    rt_kprintf("PocketJS: starting bundle (%lu bytes)\n",
               (unsigned long)config.bundle_length);
    s_pocket = pocket_edgi_talk_start(&config);
    if (!s_pocket)
    {
        rt_kprintf("PocketJS: start failed\n");
        return;
    }

    rt_kprintf("PocketJS: started (%s, ABI %lu)\n", compiled->id,
               (unsigned long)compiled->host_abi);
    for (;;)
    {
        status = pocket_edgi_talk_tick(s_pocket);
        if (status != POCKET_STATUS_OK)
        {
            rt_kprintf("PocketJS: tick failed (%ld)\n", (long)status);
            break;
        }
        rt_thread_mdelay(1000U / (compiled->tick_hz ? compiled->tick_hz : 60U));
    }
    pocket_edgi_talk_stop(s_pocket);
    s_pocket = RT_NULL;
}

int pocketjs_edgi_talk_thread_start(void)
{
    rt_err_t status;

    status = rt_thread_init(&s_pocketjs_thread, "pocketjs", pocketjs_thread_entry,
                            RT_NULL, s_pocketjs_stack,
                            sizeof(s_pocketjs_stack), 18, 10);
    if (status != RT_EOK)
        return status;
    return rt_thread_startup(&s_pocketjs_thread);
}
