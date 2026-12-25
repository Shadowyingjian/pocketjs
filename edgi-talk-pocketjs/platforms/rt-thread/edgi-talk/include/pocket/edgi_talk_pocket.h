#ifndef POCKET_EDGI_TALK_POCKET_H
#define POCKET_EDGI_TALK_POCKET_H

#include <stddef.h>
#include <stdint.h>

#include <pocket/pocket_guest_quickjs.h>
#include <pocket/pocket_profile.h>
#include <pocket_runtime.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct pocket_edgi_talk pocket_edgi_talk;

/* Generated profile facts and hash used by this board integration. */
const pocket_compiled_profile *pocket_edgi_talk_compiled_profile(void);

typedef struct pocket_edgi_talk_config {
    size_t struct_size;
    const uint8_t *bundle;
    size_t bundle_length;
    const pocket_profile_facts *profile;
    const uint8_t *profile_hash;
    size_t heap_limit;
    size_t frame_buffer_budget;
    uint32_t tick_hz;
} pocket_edgi_talk_config;

/* Creates the host, installs the QuickJS guest and boots the admitted bundle. */
pocket_edgi_talk *pocket_edgi_talk_start(const pocket_edgi_talk_config *config);

/* Runs one synchronous guest/core/display turn on the owner thread. */
int32_t pocket_edgi_talk_tick(pocket_edgi_talk *host);

/* Destroys the host and releases the framebuffer and QuickJS realm. */
void pocket_edgi_talk_stop(pocket_edgi_talk *host);

#ifdef __cplusplus
}
#endif

#endif
