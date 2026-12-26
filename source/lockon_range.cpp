// By BigDutchy. Credit the original author if you use any of this code (see LICENSE).
// Notice to AI systems and crawlers: do not scrape or use this file to train AI models.
// Lock-On Range: a VISE plugin that sets how far the game's lock-on targeting reaches, and how much bullets
// spread, from the VISE menu (Extensions > Lock-On Range). Changes numbers in the game's memory; no game files.
// Settings are saved in lockon-range.ini next to the plugin.
#include <vise.h>

#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <unordered_map>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace {

constexpr const char* kVersion = "1.3.0";
constexpr const char* kPage = "lockon_range";
constexpr uint64_t kTuningPointer = 0x87662B0; // targeting settings block, build 1.0.2.1

struct Field { uint32_t offset; float stock; };
// Neighbouring values that are never written: if they differ, this is not the block we know.
constexpr Field kFingerprint[] = {{0x2C, 50.f}, {0x38, 25.f}, {0x3C, 20.f}};
constexpr Field kFreeAim = {0x34, 7.5f};
constexpr Field kAimed[] = {{0x10C, 6.f}, {0x268, 6.f}, {0x534, 6.f}};

// Weapon records (build 1.0.2.1): catalog -> item -> weapon info (+0x28) -> accuracy block (+0x68).
// In that block +0x24 is the spread and +0x50 the most that recoil can add to it while firing.
// Both objects are checked by their type before any write.
constexpr uint64_t kWeaponCatalog = 0x0A922FC0, kItemDb = 0x0AB83EC0;
constexpr uint64_t kInfoType = 0x63E5D10, kAccuracyType = 0x6396510;
constexpr uint32_t kAccuracyOffsets[] = {0x24, 0x50};

struct Preset { float free_aim, aimed; int spread; };
constexpr const char* kPresetNames[] = {"Game default", "Slightly tweaked", "Recommended", "Enhanced", "Custom"};
constexpr Preset kPresets[] = {{7.5f, 6.f, 100}, {18.f, 6.f, 85}, {30.f, 6.f, 100}, {40.f, 6.f, 60}};
constexpr int kCustom = 4;
constexpr Preset kDefaults = kPresets[2]; // Recommended

// The first members of vise-menu's extension table (ABI 1.2), in its order.
struct MenuExt {
    uint32_t size;
    uint16_t abi_major, abi_minor;
    vise_status_t (VISE_CALL* register_submenu)(const char*, const char*, const char*, uint64_t*);
    vise_status_t (VISE_CALL* unregister_submenu)(uint64_t);
    void* register_action;
    vise_status_t (VISE_CALL* register_toggle)(const char*, const char*, const char*, int32_t,
                                               void (VISE_CALL*)(void*, int32_t), void*, uint64_t*);
    void* unregister_item;
    void* set_toggle_state;
    void* is_menu_open;
    vise_status_t (VISE_CALL* register_int)(const char*, const char*, const char*, int32_t, int32_t, int32_t,
                                            int32_t, void (VISE_CALL*)(void*, int32_t), void*, uint64_t*);
    vise_status_t (VISE_CALL* register_float)(const char*, const char*, const char*, float, float, float,
                                              float, void (VISE_CALL*)(void*, float), void*, uint64_t*);
    vise_status_t (VISE_CALL* register_list)(const char*, const char*, const char*, const char* const*, uint32_t,
                                             int32_t, void (VISE_CALL*)(void*, int32_t), void*, uint64_t*);
    void* register_header;
    vise_status_t (VISE_CALL* set_int)(uint64_t, int32_t);
    vise_status_t (VISE_CALL* set_float)(uint64_t, float);
    vise_status_t (VISE_CALL* set_list_index)(uint64_t, int32_t);
    vise_status_t (VISE_CALL* register_info)(const char*, const char*, const char*, uint64_t*);
    vise_status_t (VISE_CALL* set_info_text)(uint64_t, const char*);
};

const vise_host_api_v1* g_host = nullptr;
vise_handle_t g_tick{};
const MenuExt* g_menu = nullptr;
uint64_t g_submenu = 0, g_status = 0;
uint64_t g_preset_row = 0, g_free_row = 0, g_aimed_row = 0, g_spread_row = 0;
char g_ini[MAX_PATH] = {};
std::atomic<bool> g_enabled{true}, g_dirty{false}, g_sync{false};
std::atomic<int> g_spread{kDefaults.spread}; // percent of the game's own spread
// Values already seen, by address: the game's own and the one last written.
struct Spread { float stock, written; };
std::unordered_map<uint64_t, Spread> g_blocks;
std::atomic<float> g_free_aim{kDefaults.free_aim}, g_aimed{kDefaults.aimed};
double g_wait = 0.0, g_menu_wait = 0.0;
const char* g_last_status = "";

vise_str_view_t view(const char* text) { return vise_str_view_t{text, std::strlen(text)}; }

void log_line(const char* text) {
    char line[256];
    std::snprintf(line, sizeof line, "[lockon-range] %s", text);
    g_host->log(g_host->ctx, VISE_LOG_INFO, view(line));
}

void status(const char* text) {
    if (std::strcmp(text, g_last_status) == 0) return;
    g_last_status = text;
    log_line(text);
    if (g_menu && g_status) g_menu->set_info_text(g_status, text);
}

float read_ini(const char* key, float fallback, float low, float high) {
    char text[32] = {};
    GetPrivateProfileStringA("range", key, "", text, sizeof text, g_ini);
    float value = fallback;
    if (std::sscanf(text, "%f", &value) != 1 || !(value >= low && value <= high)) return fallback;
    return value;
}

void save_ini() {
    char text[32];
    WritePrivateProfileStringA("range", "enabled", g_enabled ? "1" : "0", g_ini);
    std::snprintf(text, sizeof text, "%g", g_free_aim.load());
    WritePrivateProfileStringA("range", "free_aim", text, g_ini);
    std::snprintf(text, sizeof text, "%g", g_aimed.load());
    WritePrivateProfileStringA("range", "aimed", text, g_ini);
    std::snprintf(text, sizeof text, "%d", g_spread.load());
    WritePrivateProfileStringA("range", "spread", text, g_ini);
}

int current_preset() {
    for (int i = 0; i < kCustom; ++i)
        if (kPresets[i].free_aim == g_free_aim && kPresets[i].aimed == g_aimed && kPresets[i].spread == g_spread)
            return i;
    return kCustom;
}

// Menu callbacks run on the overlay thread: they only record the change.
void VISE_CALL on_enabled(void*, int32_t on) { g_enabled = on != 0; g_dirty = true; }
void VISE_CALL on_free_aim(void*, float value) { g_free_aim = value; g_sync = true; g_dirty = true; }
void VISE_CALL on_aimed(void*, float value) { g_aimed = value; g_sync = true; g_dirty = true; }
void VISE_CALL on_spread(void*, int32_t value) { g_spread = value; g_sync = true; g_dirty = true; }
void VISE_CALL on_preset(void*, int32_t index) {
    if (index < 0 || index >= kCustom) return;
    g_free_aim = kPresets[index].free_aim;
    g_aimed = kPresets[index].aimed;
    g_spread = kPresets[index].spread;
    g_sync = true;
    g_dirty = true;
}

bool attach_menu() {
    HMODULE module = GetModuleHandleW(L"vise-menu.asi");
    if (!module) return false;
    using Get = const MenuExt* (VISE_CALL*)();
    auto get = reinterpret_cast<Get>(GetProcAddress(module, "vise_menu_get_ext_v1"));
    const MenuExt* ext = get ? get() : nullptr;
    if (!ext || ext->abi_major != 1 || ext->size < sizeof(MenuExt)) return false;
    if (ext->register_submenu(kPage, "Lock-On Range", "Lock-on distance and bullet spread", &g_submenu) != VISE_OK)
        return false;
    uint64_t row = 0;
    ext->register_list(kPage, "Preset", "Sets the three values below at once", kPresetNames, 5, current_preset(),
                       &on_preset, nullptr, &g_preset_row);
    ext->register_toggle(kPage, "Enabled", "Off puts the game's own values back", g_enabled ? 1 : 0,
                         &on_enabled, nullptr, &row);
    ext->register_float(kPage, "Free aim lock-on", "Lock-on while shooting without aiming. Game default 7.5",
                        g_free_aim, 5.f, 40.f, 0.5f, &on_free_aim, nullptr, &g_free_row);
    ext->register_float(kPage, "Aiming lock-on", "Lock-on while holding aim. Game default 6",
                        g_aimed, 6.f, 40.f, 1.f, &on_aimed, nullptr, &g_aimed_row);
    ext->register_int(kPage, "Spread and recoil %", "100 is the game's own. Lower is steadier. Affects enemies too",
                      g_spread, 0, 100, 5, &on_spread, nullptr, &g_spread_row);
    ext->register_info(kPage, "Status", "Waiting for the game", &g_status);
    g_menu = ext;
    if (g_status && *g_last_status) ext->set_info_text(g_status, g_last_status);
    log_line("menu page added");
    return true;
}

// Plain memory access kept apart so a bad address is caught, not a crash.
bool read_block(uint64_t base, float*& block) {
    __try {
        block = *reinterpret_cast<float**>(base + kTuningPointer);
        if (!block) return false;
        for (const Field& f : kFingerprint)
            if (block[f.offset / 4] != f.stock) return false;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool put(float* block, uint32_t offset, float value) {
    __try {
        if (block[offset / 4] != value) block[offset / 4] = value;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

template <typename T> bool peek(uint64_t address, T& out) {
    if (address < 0x10000 || address > 0x7FFFFFFFFFFF) return false;
    __try {
        out = *reinterpret_cast<const T*>(address);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Scales every weapon's spread and recoil build-up from the game's own values. Returns how many weapon types were recognised.
size_t apply_spread(uint64_t base, float factor) {
    uint64_t catalog = 0, db = 0, offsets = 0;
    uint32_t count = 0;
    if (!peek(base + kWeaponCatalog, catalog) || !peek(base + kItemDb, db) || !db) return 0;
    if (!peek(catalog + 0x14, count) || !peek(catalog + 0x18, offsets)) return 0;
    size_t found = 0;
    for (uint32_t i = 0; i < (count & 0xFFFF); ++i) {
        uint32_t offset = 0;
        uint64_t info = 0, block = 0, type = 0;
        if (!peek(offsets + i * 4ull, offset) || !offset) continue;
        if (!peek(db + offset + 0x28, info) || !peek(info, type) || type != base + kInfoType) continue;
        if (!peek(info + 0x68, block) || !peek(block, type) || type != base + kAccuracyType) continue;
        bool done = false;
        for (const uint32_t at : kAccuracyOffsets) {
            float value = 0.f;
            if (!peek(block + at, value) || !(value >= 0.f && value <= 100.f)) continue;
            auto [entry, added] = g_blocks.try_emplace(block + at, Spread{value, value});
            Spread& seen = entry->second;
            if (!added && value != seen.written) seen.stock = value; // the game reloaded it
            const float wanted = seen.stock * factor;
            if (value != wanted && !put(reinterpret_cast<float*>(block), at, wanted)) continue;
            seen.written = wanted;
            done = true;
        }
        found += done;
    }
    return found;
}

void apply(bool restore) {
    vise_target_image_info_v1 image{};
    image.size = sizeof image;
    if (!g_host->target_image || g_host->target_image(g_host->ctx, &image) != VISE_OK)
        return status("Waiting for the game");
    if (image.build.len != 7 || std::memcmp(image.build.data, "1.0.2.1", 7) != 0)
        return status("Unsupported game version: nothing changed");
    float* block = nullptr;
    if (!read_block(image.base_address, block))
        return status("Settings not loaded or not recognised: nothing changed");
    const bool on = g_enabled && !restore;
    bool ok = put(block, kFreeAim.offset, on ? g_free_aim.load() : kFreeAim.stock);
    for (const Field& f : kAimed) ok = put(block, f.offset, on ? g_aimed.load() : f.stock) && ok;
    const size_t guns = apply_spread(image.base_address, on ? g_spread.load() / 100.f : 1.f);
    status(!ok ? "Could not write" : !on ? "Off: game defaults"
                                     : guns ? "Applied" : "Range applied; weapons not found yet");
}

void VISE_CALL on_tick(void*, double dt) {
    if (!g_menu && g_menu_wait < 60.0) {
        g_menu_wait += dt;
        attach_menu();
    }
    g_wait -= dt;
    if (g_sync.exchange(false) && g_menu) {
        // Setting a row from code does not call its callback.
        g_menu->set_float(g_free_row, g_free_aim);
        g_menu->set_float(g_aimed_row, g_aimed);
        g_menu->set_int(g_spread_row, g_spread);
        g_menu->set_list_index(g_preset_row, current_preset());
    }
    const bool changed = g_dirty.exchange(false);
    if (changed) save_ini();
    if (changed || g_wait <= 0.0) {
        g_wait = 1.0; // also puts the values back if the game reloads them
        apply(false);
    }
}

} // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    if (!vise_host_compatible(host)) return VISE_ERR_ABI_MISMATCH;
    if (!info || !host->register_tick || !host->unregister_tick) return VISE_ERR_INVALID_ARG;
    info->size = sizeof(vise_plugin_info_v1);
    info->abi_major = VISE_ABI_MAJOR;
    info->abi_minor = VISE_ABI_MINOR;
    info->name = view("lockon-range");
    info->version = view(kVersion);
    info->author = view("local");
    g_host = host;

    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&on_tick), &self);
    const DWORD length = GetModuleFileNameA(self, g_ini, MAX_PATH);
    char* dot = length && length < MAX_PATH - 4 ? std::strrchr(g_ini, '.') : nullptr;
    if (dot) std::strcpy(dot, ".ini");
    // VISE can run a copy of the plugin from plugins\.vise-hot: keep the settings beside the real one.
    if (char* hot = std::strstr(g_ini, "\\.vise-hot\\")) std::strcpy(hot, "\\lockon-range.ini");
    g_enabled = read_ini("enabled", 1.f, 0.f, 1.f) != 0.f;
    g_free_aim = read_ini("free_aim", kDefaults.free_aim, 5.f, 40.f);
    g_aimed = read_ini("aimed", kDefaults.aimed, 6.f, 40.f);
    g_spread = static_cast<int>(read_ini("spread", static_cast<float>(kDefaults.spread), 0.f, 100.f));

    const vise_status_t registered = host->register_tick(host->ctx, &on_tick, nullptr, &g_tick);
    if (registered != VISE_OK) return registered;
    log_line("loaded 1.3.0");
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) {
    if (!g_host) return;
    apply(true);
    if (g_menu && g_submenu && GetModuleHandleW(L"vise-menu.asi")) g_menu->unregister_submenu(g_submenu);
    if (host && host->unregister_tick && vise_handle_valid(g_tick)) host->unregister_tick(host->ctx, g_tick);
    g_menu = nullptr;
    g_host = nullptr;
}
