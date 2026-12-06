/* Client-side outfit view substitution, audited against ROB RUN build 27148287.
 * It changes a local rendering lookup, never the replicated snapshot item.
 * Other players wearing the same original item can look changed on this PC.
 * The live behavior still needs an in-game check on this build.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include "rr_skin.h"
#include "rr_skin_catalog.h"
#include "rr_game.h"
#include "rr_mem.h"
#include "rr_unity.h"
#include "robrun_offsets.h"

typedef struct {
    uint64_t battle, updater, loading, snapshot, customizer, views, dict;
    uint64_t real_description;
    int female;
    char real_id[96];
} SKIN_CONTEXT;
typedef struct {
    uint32_t pid;
    uint64_t dict, key_address, value_address, original, applied;
    char real_id[96], wanted_id[96];
    int active;
} SKIN_SWAP;

static SRWLOCK g_skin_lock = SRWLOCK_INIT;
static RR_SKIN_OPTION g_options[RR_SKIN_MAX];
static int g_option_count;
static int g_option_female = -1;
static int g_detected_female = -1;
static uint64_t g_option_views;
static SKIN_SWAP g_swap;
static SKIN_SWAP g_head_swap;
static SKIN_CONTEXT g_context;
static char g_skin_status[160] = "Original outfit";
static char g_skeleton_status[160] = "Default model";
static DWORD g_last_resolve, g_last_options, g_last_tick;
static DWORD g_last_head_tick;
static uint32_t g_last_pid;
static volatile LONG g_skin_stopping;
static uint64_t g_bald_snapshot;
static uint8_t g_bald_original;

static uint64_t hexa_read_outfit_pointer(uint64_t a) { return PL(a) ? rr_u64(a) : 0; }
static int hexa_outfit_class_is(uint64_t p, const char* name) { return PL(p) && u_is(p, name); }
static int hexa_outfit_class_has(uint64_t p, const char* part) {
    char name[128];
    return PL(p) && u_class_name(u_klass(p), name, sizeof(name)) && strstr(name, part) != NULL;
}
static void hexa_set_outfit_status(const char* message) {
    snprintf(g_skin_status, sizeof(g_skin_status), "%s", message);
}
static int hexa_outfit_id_of(uint64_t object, char* out, size_t n) {
    out[0] = 0;
    if (!PL(object)) return 0;
    uint64_t s = hexa_outfit_class_is(object, "String") ? object : hexa_read_outfit_pointer(object + 0x10);
    if (!PL(s) || !u_string(s, out, n)) return 0;
    for (const unsigned char* p = (const unsigned char*)out; *p; ++p)
        if (*p < 32) { out[0] = 0; return 0; }
    return 1;
}
static int hexa_same_outfit_id(const char* a, const char* b) {
    for (;;) {
        while (*a == '_') ++a;
        while (*b == '_') ++b;
        int x = tolower((unsigned char)*a), y = tolower((unsigned char)*b);
        if (x != y) return 0;
        if (!x) return 1;
        ++a; ++b;
    }
}
static int hexa_outfit_catalog_index(int gender, int choice, int live_gender) {
    const RR_SKIN_CATALOG_ENTRY* desired = rr_skin_catalog_choice(gender, choice);
    if (!desired) return 0;
    if (gender != live_gender) {
        const RR_SKIN_CATALOG_ENTRY* counterpart = 0;
        for (int i = 0; i < RR_SKIN_CATALOG_COUNT; ++i)
            if (!strcmp(rr_skin_catalog[live_gender][i].name, desired->name)) {
                counterpart = &rr_skin_catalog[live_gender][i];
                break;
            }
        if (!counterpart) return 0;
        desired = counterpart;
    }
    for (int i = 0; i < g_option_count; ++i)
        if (hexa_same_outfit_id(g_options[i].id, desired->id)) return i + 1;
    return 0;
}
/* Both loading snapshots can remain allocated after a character sex change.
 * Read the active character's customization value instead of choosing the
 * first snapshot that happens to exist. */
static int hexa_character_gender(uint64_t player) {
    uint64_t battle_character = hexa_read_outfit_pointer(player + 0x20);
    if (!hexa_outfit_class_is(battle_character, "BattleCharacterModel"))
        battle_character = rr_local_player();
    if (!hexa_outfit_class_is(battle_character, "BattleCharacterModel")) return -1;

    uint64_t model = hexa_read_outfit_pointer(battle_character + RR_OFF_CHAR_CUSTOMIZATION);
    if (!hexa_outfit_class_is(model, "CustomizationModel")) return -1;
    uint64_t data = hexa_read_outfit_pointer(model + 0x10);
    if (!hexa_outfit_class_is(data, "CustomizationData")) return -1;
    uint64_t sex_value = hexa_read_outfit_pointer(data + 0x20);
    uint64_t description = hexa_read_outfit_pointer(sex_value + 0x18);
    if (!hexa_outfit_class_is(description, "CharacterSexDescription")) return -1;
    uint32_t sex = rr_u32(description + 0x18);
    return sex <= 1 ? (int)sex : -1;
}
static int hexa_read_outfit_context(SKIN_CONTEXT* c, int* detected_female) {
    memset(c, 0, sizeof(*c));
    *detected_female = -1;
    if (!game_skin_roots(&c->battle, &c->updater)) return 0;
    uint64_t player = hexa_read_outfit_pointer(c->battle + 0xD0);
    if (!hexa_outfit_class_is(player, "PlayerEntityModel")) return 0;
    uint64_t client = hexa_read_outfit_pointer(player + 0x18);
    if (!hexa_outfit_class_is(client, "PlayerClientModel")) return 0;
    uint64_t female_loading = hexa_read_outfit_pointer(client + 0xF0);
    uint64_t male_loading = hexa_read_outfit_pointer(client + 0xE8);
    uint64_t female_snapshot = hexa_read_outfit_pointer(female_loading + 0x28);
    uint64_t male_snapshot = hexa_read_outfit_pointer(male_loading + 0x28);
    int has_female = hexa_outfit_class_is(female_snapshot, "CustomizationFemaleSnapshotModel");
    int has_male = hexa_outfit_class_is(male_snapshot, "CustomizationMaleSnapshotModel");
    int active_sex = hexa_character_gender(player);
    if (active_sex < 0 && has_female != has_male)
        active_sex = has_female ? 1 : 0;
    *detected_female = active_sex;
    if (active_sex == 1 && has_female) {
        c->female = 1; c->loading = female_loading; c->snapshot = female_snapshot;
    } else if (active_sex == 0 && has_male) {
        c->female = 0; c->loading = male_loading; c->snapshot = male_snapshot;
    } else return 0;
    c->customizer = hexa_read_outfit_pointer(c->snapshot + 0x10);
    if (!hexa_outfit_class_is(c->customizer, "CustomizerViewDescription")) return 0;
    c->views = hexa_read_outfit_pointer(c->customizer + (c->female ? 0x88 : 0x20));
    if (!hexa_outfit_class_is(c->views, c->female ? "CharacterFBodiesViewDescription" :
                                      "CharacterBodiesViewDescription")) return 0;
    c->dict = hexa_read_outfit_pointer(c->views + 0x20);
    if (!hexa_outfit_class_has(c->dict, "Dictionary")) return 0;
    c->real_description = hexa_read_outfit_pointer(c->snapshot + (c->female ? 0x20 : 0x28));
    if (!hexa_outfit_class_is(c->real_description, c->female ? "CharacterFBodyDescription" :
                                               "CharacterBodyDescription") ||
        !hexa_outfit_id_of(c->real_description, c->real_id, sizeof(c->real_id))) return 0;
    return 1;
}
static int hexa_read_outfit_options(const SKIN_CONTEXT* c) {
    uint64_t list = hexa_read_outfit_pointer(c->views + 0x18), data = 0;
    int count = u_list(list, &data), total = 0;
    if (count < 1 || count > 4096) return 0;
    for (int i = 0; i < count && total < RR_SKIN_MAX; ++i) {
        uint64_t item = hexa_read_outfit_pointer(data + (uint64_t)i * 8);
        if (!hexa_outfit_class_is(item, c->female ? "CharacterFBodyViewDescription" :
                                      "CharacterBodyViewDescription")) continue;
        uint64_t identified = hexa_read_outfit_pointer(item + 0x10);
        char id[96];
        if (!hexa_outfit_id_of(identified, id, sizeof(id))) continue;
        int duplicate = 0;
        for (int j = 0; j < total; ++j) if (hexa_same_outfit_id(g_options[j].id, id)) duplicate = 1;
        if (duplicate) continue;
        RR_SKIN_OPTION* option = &g_options[total++];
        snprintf(option->id, sizeof(option->id), "%s", id);
        snprintf(option->label, sizeof(option->label), "%s", id);
        uint64_t name = hexa_read_outfit_pointer(item + 0x30);
        uint64_t localized = hexa_outfit_class_has(name, "LocalizedString") ? hexa_read_outfit_pointer(name + 0xA0) : 0;
        if (PL(localized)) u_string(localized, option->label, sizeof(option->label));
        const RR_SKIN_CATALOG_ENTRY* known = rr_skin_catalog_find(id);
        if (known) snprintf(option->label, sizeof(option->label), "%s", known->name);
        if (!option->label[0]) snprintf(option->label, sizeof(option->label), "%s", id);
    }
    return total;
}
static int hexa_find_outfit_dictionary_entry(uint64_t dict, const char* real_id, const char* wanted_id,
                     uint64_t* real_key, uint64_t* real_value_address,
                     uint64_t* real_value, uint64_t* wanted_value) {
    int count = 0, stride = 0;
    uint64_t entries = 0;
    *real_key = *real_value_address = *real_value = *wanted_value = 0;
    if (!u_dict(dict, &count, &entries, &stride) || count > 8192 || stride != 0x18) return 0;
    for (int i = 0; i < count; ++i) {
        uint64_t entry = entries + (uint64_t)i * 0x18;
        if (rr_i32(entry + 4) < -1) continue;
        uint64_t key = hexa_read_outfit_pointer(entry + 8);
        char id[96];
        if (!hexa_outfit_id_of(key, id, sizeof(id))) continue;
        if (hexa_same_outfit_id(id, real_id)) {
            *real_key = key;
            *real_value_address = entry + 0x10;
            *real_value = hexa_read_outfit_pointer(*real_value_address);
        }
        if (hexa_same_outfit_id(id, wanted_id)) *wanted_value = hexa_read_outfit_pointer(entry + 0x10);
        if (*real_value_address && *wanted_value) break;
    }
    return *real_value_address && *wanted_value;
}
static int hexa_restore_outfit_locked(void) {
    SKIN_SWAP s = g_swap;
    memset(&g_swap, 0, sizeof(g_swap));
    if (!s.active || s.pid != g_rr_pid || !PL(s.value_address) ||
        !hexa_outfit_class_has(s.dict, "Dictionary")) return 0;
    char id[96];
    if (!hexa_outfit_id_of(s.key_address, id, sizeof(id)) || !hexa_same_outfit_id(id, s.real_id)) return 0;
    if (hexa_read_outfit_pointer(s.value_address) != s.applied) return 0;
    return rr_write(s.value_address, &s.original, sizeof(s.original));
}
static int hexa_restore_head_locked(void) {
    SKIN_SWAP s = g_head_swap;
    memset(&g_head_swap, 0, sizeof(g_head_swap));
    if (!s.active || s.pid != g_rr_pid || !PL(s.value_address) ||
        !hexa_outfit_class_has(s.dict, "Dictionary")) return 0;
    char id[96];
    if (!hexa_outfit_id_of(s.key_address, id, sizeof(id)) || !hexa_same_outfit_id(id, s.real_id)) return 0;
    if (hexa_read_outfit_pointer(s.value_address) != s.applied) return 0;
    return rr_write(s.value_address, &s.original, sizeof(s.original));
}
static void hexa_restore_bald_locked(void) {
    if (g_bald_snapshot && hexa_outfit_class_has(g_bald_snapshot, "Customization"))
        rr_write(g_bald_snapshot + 0xB5, &g_bald_original, sizeof(g_bald_original));
    g_bald_snapshot = 0;
}
static void hexa_bump_model_version(uint64_t address) {
    if (!PL(address)) return;
    int32_t version;
    if (!rr_read(address, &version, sizeof(version))) return;
    version = version == INT_MAX ? 0 : version + 1;
    rr_write(address, &version, sizeof(version));
}
static void hexa_rebuild_local_model(const SKIN_CONTEXT* c) {
    if (!hexa_outfit_class_is(c->snapshot, c->female ? "CustomizationFemaleSnapshotModel" :
                                      "CustomizationMaleSnapshotModel")) return;
    hexa_bump_model_version(c->snapshot + 0x18);
    hexa_bump_model_version(c->loading + 0x18);
    uint64_t dict = hexa_read_outfit_pointer(c->updater + 0x110), entries = 0;
    int count = 0, stride = 0;
    int32_t local_id = rr_i32(c->updater + 0x28);
    if (local_id < 0 || !u_dict(dict, &count, &entries, &stride) || count > 512 || stride != 0x18)
        return;
    for (int i = 0; i < count; ++i) {
        uint64_t entry = entries + (uint64_t)i * 0x18;
        if (rr_i32(entry + 8) != local_id) continue;
        uint64_t view = hexa_read_outfit_pointer(entry + 0x10);
        if (!hexa_outfit_class_is(view, "BattleCharacterEntityView")) break;
        uint64_t customization = hexa_read_outfit_pointer(view + 0xB8);
        if (!hexa_outfit_class_is(customization, "CharacterCustomizationView")) {
            uint64_t battle_customization = hexa_read_outfit_pointer(view + 0xC0);
            if (hexa_outfit_class_is(battle_customization, "BattleCharacterCustomizationView"))
                customization = hexa_read_outfit_pointer(battle_customization + 0x20);
        }
        if (hexa_outfit_class_is(customization, "CharacterCustomizationView")) {
            const uint8_t zero = 0;
            rr_write(customization + 0x128, &zero, sizeof(zero));
        }
        break;
    }
}
void rr_skin_tick(int selected_index, int selected_choice, int selected_gender, int catalog_v2) {
    if (InterlockedCompareExchange(&g_skin_stopping, 0, 0)) return;
    DWORD now = GetTickCount();
    if (now - g_last_tick < 150) return;
    g_last_tick = now;
    AcquireSRWLockExclusive(&g_skin_lock);
    if (InterlockedCompareExchange(&g_skin_stopping, 0, 0)) {
        ReleaseSRWLockExclusive(&g_skin_lock);
        return;
    }
    if (g_last_pid != g_rr_pid) {
        memset(&g_swap, 0, sizeof(g_swap));
        memset(&g_head_swap, 0, sizeof(g_head_swap));
        g_bald_snapshot = 0;
        memset(&g_context, 0, sizeof(g_context));
        g_option_count = 0; g_option_views = 0; g_option_female = -1;
        g_detected_female = -1;
        g_last_resolve = g_last_options = 0; g_last_pid = g_rr_pid;
    }
    int requested = catalog_v2 ? selected_choice : selected_index;
    if (requested <= 0 && g_swap.active && hexa_restore_outfit_locked())
        hexa_rebuild_local_model(&g_context);
    if (!g_rr_pid || !rr_drv_ready()) {
        hexa_set_outfit_status(requested <= 0 ?
                   "Original outfit" : "Selected outfit saved; waiting for the game");
        ReleaseSRWLockExclusive(&g_skin_lock);
        return;
    }
    if (!g_last_resolve || now - g_last_resolve >= 1000) {
        SKIN_CONTEXT next;
        int detected_female = -1;
        g_last_resolve = now;
        if (!hexa_read_outfit_context(&next, &detected_female)) {
            g_detected_female = detected_female;
            if (g_swap.active && hexa_restore_outfit_locked()) hexa_rebuild_local_model(&g_context);
            memset(&g_context, 0, sizeof(g_context));
            g_option_count = 0; g_option_views = 0; g_option_female = -1;
            g_last_options = 0;
            hexa_set_outfit_status(requested <= 0 ?
                       "Original outfit" : "Selected outfit saved; waiting for live outfit data");
            ReleaseSRWLockExclusive(&g_skin_lock);
            return;
        }
        g_detected_female = detected_female;
        if (g_swap.active && g_swap.dict != next.dict) hexa_restore_outfit_locked();
        g_context = next;
        if (g_option_views != next.views || g_option_female != next.female)
            g_last_options = 0;
    }
    SKIN_CONTEXT* c = &g_context;
    if (!c->dict || !hexa_outfit_class_has(c->dict, "Dictionary")) {
        hexa_set_outfit_status("Outfit lookup unavailable");
        ReleaseSRWLockExclusive(&g_skin_lock);
        return;
    }
    if (!g_last_options || now - g_last_options >= 5000) {
        g_option_count = hexa_read_outfit_options(c);
        g_option_views = c->views; g_option_female = c->female; g_last_options = now;
    }
    if (catalog_v2) {
        selected_index = selected_choice > 0 ?
            hexa_outfit_catalog_index(selected_gender, selected_choice, c->female) : 0;
        if (selected_choice > 0 && selected_index <= 0) {
            if (g_swap.active && hexa_restore_outfit_locked()) hexa_rebuild_local_model(c);
            hexa_set_outfit_status(g_option_count ? "Outfit unavailable for this character" :
                                      "Waiting for the live outfit catalog");
            ReleaseSRWLockExclusive(&g_skin_lock);
            return;
        }
    }
    if (selected_index <= 0) {
        hexa_set_outfit_status("Original outfit");
        ReleaseSRWLockExclusive(&g_skin_lock);
        return;
    }
    if (selected_index > g_option_count) {
        if (hexa_restore_outfit_locked()) hexa_rebuild_local_model(c);
        hexa_set_outfit_status(g_option_count ? "Select an available outfit" : "Outfit catalog unavailable");
        ReleaseSRWLockExclusive(&g_skin_lock);
        return;
    }
    const char* wanted = g_options[selected_index - 1].id;
    if (hexa_same_outfit_id(wanted, c->real_id)) {
        if (hexa_restore_outfit_locked()) hexa_rebuild_local_model(c);
        hexa_set_outfit_status("Already wearing this outfit");
        ReleaseSRWLockExclusive(&g_skin_lock);
        return;
    }
    if (g_swap.active) {
        if (g_swap.dict == c->dict && hexa_same_outfit_id(g_swap.real_id, c->real_id) &&
            hexa_same_outfit_id(g_swap.wanted_id, wanted) && hexa_read_outfit_pointer(g_swap.value_address) == g_swap.applied) {
            snprintf(g_skin_status, sizeof(g_skin_status), "Selected: %s", g_options[selected_index - 1].label);
            ReleaseSRWLockExclusive(&g_skin_lock);
            return;
        }
        if (hexa_restore_outfit_locked()) hexa_rebuild_local_model(c);
    }
    uint64_t real_key, value_address, real_value, wanted_value;
    if (!hexa_find_outfit_dictionary_entry(c->dict, c->real_id, wanted, &real_key, &value_address,
                   &real_value, &wanted_value)) {
        hexa_set_outfit_status("Outfit not present in the live lookup");
    } else if (!hexa_outfit_class_has(real_value, "BodyViewDescription") ||
               !hexa_outfit_class_has(wanted_value, "BodyViewDescription")) {
        hexa_set_outfit_status("Outfit lookup type mismatch");
    } else if (!rr_write(value_address, &wanted_value, sizeof(wanted_value)) ||
               hexa_read_outfit_pointer(value_address) != wanted_value) {
        hexa_set_outfit_status("Outfit write failed");
    } else {
        g_swap.pid = g_rr_pid; g_swap.dict = c->dict; g_swap.key_address = real_key;
        g_swap.value_address = value_address; g_swap.original = real_value;
        g_swap.applied = wanted_value; g_swap.active = 1;
        snprintf(g_swap.real_id, sizeof(g_swap.real_id), "%s", c->real_id);
        snprintf(g_swap.wanted_id, sizeof(g_swap.wanted_id), "%s", wanted);
        hexa_rebuild_local_model(c);
        snprintf(g_skin_status, sizeof(g_skin_status), "Selected: %s", g_options[selected_index - 1].label);
    }
    ReleaseSRWLockExclusive(&g_skin_lock);
}
void rr_skeleton_tick(int enabled) {
    if (InterlockedCompareExchange(&g_skin_stopping, 0, 0)) return;
    DWORD now = GetTickCount();
    if (now - g_last_head_tick < 150) return;
    g_last_head_tick = now;
    AcquireSRWLockExclusive(&g_skin_lock);
    if (!enabled) {
        int changed = hexa_restore_head_locked();
        hexa_restore_bald_locked();
        if (changed) hexa_rebuild_local_model(&g_context);
        snprintf(g_skeleton_status, sizeof(g_skeleton_status), "Default model");
        ReleaseSRWLockExclusive(&g_skin_lock);
        return;
    }
    SKIN_CONTEXT* c = &g_context;
    if (!g_rr_pid || !rr_drv_ready() || !c->customizer || !c->snapshot) {
        snprintf(g_skeleton_status, sizeof(g_skeleton_status), "Waiting for game character");
        ReleaseSRWLockExclusive(&g_skin_lock);
        return;
    }
    uint64_t views = hexa_read_outfit_pointer(c->customizer + (c->female ? 0x98 : 0x30));
    uint64_t real_description = hexa_read_outfit_pointer(c->snapshot + (c->female ? 0x30 : 0x38));
    uint64_t dict = hexa_read_outfit_pointer(views + 0x20);
    char real_id[96];
    const char* wanted = c->female ? "f_head_5" : "head_8";
    if (!hexa_outfit_class_is(views, c->female ? "CharacterFHeadsViewDescription" : "CharacterHeadsViewDescription") ||
        !hexa_outfit_class_is(real_description, c->female ? "CharacterFHeadDescription" : "CharacterHeadDescription") ||
        !hexa_outfit_class_has(dict, "Dictionary") || !hexa_outfit_id_of(real_description, real_id, sizeof(real_id))) {
        snprintf(g_skeleton_status, sizeof(g_skeleton_status), "Head lookup unavailable");
        ReleaseSRWLockExclusive(&g_skin_lock);
        return;
    }
    if (g_head_swap.active && (g_head_swap.dict != dict ||
        !hexa_same_outfit_id(g_head_swap.real_id, real_id) ||
        !hexa_same_outfit_id(g_head_swap.wanted_id, wanted) ||
        hexa_read_outfit_pointer(g_head_swap.value_address) != g_head_swap.applied)) {
        if (hexa_restore_head_locked()) hexa_rebuild_local_model(c);
        hexa_restore_bald_locked();
    }
    if (!hexa_same_outfit_id(real_id, wanted) && !g_head_swap.active) {
        uint64_t real_key, value_address, real_value, wanted_value;
        if (!hexa_find_outfit_dictionary_entry(dict, real_id, wanted, &real_key, &value_address,
                       &real_value, &wanted_value)) {
            snprintf(g_skeleton_status, sizeof(g_skeleton_status), "Skeleton head not loaded");
            ReleaseSRWLockExclusive(&g_skin_lock);
            return;
        }
        if (!hexa_outfit_class_has(real_value, "HeadViewDescription") ||
            !hexa_outfit_class_has(wanted_value, "HeadViewDescription") ||
            !rr_write(value_address, &wanted_value, sizeof(wanted_value)) ||
            hexa_read_outfit_pointer(value_address) != wanted_value) {
            snprintf(g_skeleton_status, sizeof(g_skeleton_status), "Skeleton head swap failed");
            ReleaseSRWLockExclusive(&g_skin_lock);
            return;
        }
        g_head_swap.pid = g_rr_pid; g_head_swap.dict = dict;
        g_head_swap.key_address = real_key;
        g_head_swap.value_address = value_address;
        g_head_swap.original = real_value;
        g_head_swap.applied = wanted_value;
        g_head_swap.active = 1;
        snprintf(g_head_swap.real_id, sizeof(g_head_swap.real_id), "%s", real_id);
        snprintf(g_head_swap.wanted_id, sizeof(g_head_swap.wanted_id), "%s", wanted);
        hexa_rebuild_local_model(c);
    }
    if (g_bald_snapshot != c->snapshot) {
        hexa_restore_bald_locked();
        if (rr_read(c->snapshot + 0xB5, &g_bald_original, sizeof(g_bald_original)))
            g_bald_snapshot = c->snapshot;
    }
    if (g_bald_snapshot) {
        const uint8_t bald = 1;
        rr_write(c->snapshot + 0xB5, &bald, sizeof(bald));
    }
    snprintf(g_skeleton_status, sizeof(g_skeleton_status), "Skeleton selected (experimental)");
    ReleaseSRWLockExclusive(&g_skin_lock);
}
void rr_skin_restore(void) {
    InterlockedExchange(&g_skin_stopping, 1);
    AcquireSRWLockExclusive(&g_skin_lock);
    int changed = hexa_restore_head_locked();
    hexa_restore_bald_locked();
    if (hexa_restore_outfit_locked()) changed = 1;
    if (changed) hexa_rebuild_local_model(&g_context);
    hexa_set_outfit_status("Original outfit");
    ReleaseSRWLockExclusive(&g_skin_lock);
}
void rr_skin_request_refresh(void) {
    AcquireSRWLockExclusive(&g_skin_lock);
    g_last_resolve = 0;
    g_last_options = 0;
    g_option_count = 0;
    g_option_views = 0;
    g_option_female = -1;
    g_detected_female = -1;
    hexa_set_outfit_status(g_rr_pid ? "Detecting character..." : "Waiting for game");
    ReleaseSRWLockExclusive(&g_skin_lock);
}
int rr_skin_options(RR_SKIN_OPTION* out, int capacity) {
    AcquireSRWLockShared(&g_skin_lock);
    int n = g_option_count;
    if (out && capacity > 0) {
        if (n > capacity) n = capacity;
        memcpy(out, g_options, (size_t)n * sizeof(*out));
    }
    ReleaseSRWLockShared(&g_skin_lock);
    return n;
}
int rr_skin_detected_gender(void) {
    AcquireSRWLockShared(&g_skin_lock);
    int gender = g_detected_female;
    ReleaseSRWLockShared(&g_skin_lock);
    return gender;
}
void rr_skin_status(char* out, size_t capacity) {
    if (!out || !capacity) return;
    AcquireSRWLockShared(&g_skin_lock);
    snprintf(out, capacity, "%s", g_skin_status);
    ReleaseSRWLockShared(&g_skin_lock);
}
void rr_skeleton_status(char* out, size_t capacity) {
    if (!out || !capacity) return;
    AcquireSRWLockShared(&g_skin_lock);
    snprintf(out, capacity, "%s", g_skeleton_status);
    ReleaseSRWLockShared(&g_skin_lock);
}
