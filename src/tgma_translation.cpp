// tgma_translation.cpp
//
// English translation + application configuration runtime for TGM Ace
// (ReXGlue port). See src/tgma_translation.h.

#include "tgma_translation.h"
#include "tgma_translation_data.h"

#include <rex/filesystem.h>
#include <rex/logging.h>

#include <cstring>
#include <fstream>
#include <istream>
#include <sstream>
#include <string_view>
#include <filesystem>

namespace tgma_translation {
namespace {

TranslationConfig g_config{};
bool g_loaded = false;

std::string read_file_text(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return {};
    return std::string((std::istreambuf_iterator<char>(in)),
                       std::istreambuf_iterator<char>());
}

bool has_utf8_bom(const std::string& s) {
    return s.size() >= 3 &&
           static_cast<uint8_t>(s[0]) == 0xEF &&
           static_cast<uint8_t>(s[1]) == 0xBB &&
           static_cast<uint8_t>(s[2]) == 0xBF;
}

std::string trim(std::string s) {
    const char* ws = " \t\r\n";
    size_t a = s.find_first_not_of(ws);
    if (a == std::string::npos) return {};
    size_t b = s.find_last_not_of(ws);
    return s.substr(a, b - a + 1);
}

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Writes a 32-bit value in big-endian (guest byte order) at host pointer p.
void write_be32(uint8_t* p, uint32_t v) {
    p[0] = static_cast<uint8_t>((v >> 24) & 0xFF);
    p[1] = static_cast<uint8_t>((v >> 16) & 0xFF);
    p[2] = static_cast<uint8_t>((v >> 8) & 0xFF);
    p[3] = static_cast<uint8_t>(v & 0xFF);
}

}  // namespace

TranslationConfig load_translation_config() {
    TranslationConfig cfg;  // default: Japanese (english = false), no game_root

    std::vector<std::filesystem::path> candidates;
    if (const char* env = std::getenv("TGMA_CONFIG"))
        candidates.push_back(env);
    candidates.push_back(std::filesystem::path("config.ini"));

    std::filesystem::path exe_dir = rex::filesystem::GetExecutableFolder();
    if (!exe_dir.empty()) {
        candidates.push_back(exe_dir / "config.ini");
        candidates.push_back(exe_dir.parent_path() / "config.ini");
    }

    std::filesystem::path found;
    for (const auto& c : candidates) {
        if (std::filesystem::is_regular_file(c)) {
            found = c;
            break;
        }
    }

    if (found.empty()) {
        REXLOG_INFO("[tgma translation] no config.ini found; defaulting to Japanese");
        g_config = cfg;
        g_loaded = true;
        return cfg;
    }

    REXLOG_INFO("[tgma translation] using config: {}", found.string());

    std::string content = read_file_text(found);
    if (has_utf8_bom(content)) content.erase(0, 3);

    std::istringstream iss(content);
    std::string line;
    while (std::getline(iss, line)) {
        std::string t = trim(line);
        if (t.empty()) continue;
        if (t[0] == '#' || t[0] == ';') continue;   // comment
        if (t[0] == '[') continue;                   // section header ignored

        size_t eq = t.find('=');
        if (eq == std::string::npos) continue;
        std::string key = lower(trim(t.substr(0, eq)));
        std::string val = trim(t.substr(eq + 1));   // keep case for paths

        if (key == "language") {
            std::string lv = lower(val);
            if (lv == "eng") {
                cfg.english = true;
            } else if (lv == "jap") {
                cfg.english = false;
            } else {
                REXLOG_WARN("[tgma translation] unknown language value '{}', keeping default",
                            val);
            }
        } else if (key == "game_root") {
            if (!val.empty()) {
                cfg.game_root = val;
                REXLOG_INFO("[tgma translation] game_root = {}", cfg.game_root.string());
            }
        }
    }

    g_config = cfg;
    g_loaded = true;
    REXLOG_INFO("[tgma translation] language = {}", cfg.english ? "eng" : "jap");
    return cfg;
}

bool translation_enabled() {
    if (!g_loaded) return load_translation_config().english;
    return g_config.english;
}

const std::filesystem::path& game_root() {
    if (!g_loaded) load_translation_config();
    return g_config.game_root;
}

void apply_english_translation(rex::memory::Memory* mem) {
    if (!mem) {
        REXLOG_ERROR("[tgma translation] cannot patch: memory subsystem unavailable");
        return;
    }

    size_t patched = 0;

    // --- In-place replacements (strings that fit in their existing slot) ---
    // Les pages de l'image guest (.rdata) sont mappées en lecture seule après
    // LoadXexImage() ; il faut les passer en lecture/écriture avant d'écrire.
    for (size_t i = 0; i < kInPlaceCount; ++i) {
        const auto& e = kInPlaceStrings[i];
        uint8_t* dst = mem->TranslateVirtual<uint8_t*>(e.addr);
        if (!dst) {
            REXLOG_ERROR("[tgma translation] in-place: cannot translate {:#010x}", e.addr);
            continue;
        }

        // Rendre la plage inscriptible (le jeu ne fait que lire ces chaînes
        // après le patch, on laisse les pages en lecture/écriture).
        uint32_t old_protect = 0;
        if (auto* heap = mem->LookupHeap(e.addr)) {
            if (!heap->Protect(e.addr, static_cast<uint32_t>(e.len + 1),
                               rex::memory::kMemoryProtectRead |
                                   rex::memory::kMemoryProtectWrite,
                               &old_protect)) {
                REXLOG_ERROR("[tgma translation] in-place: Protect failed for {:#010x}", e.addr);
                continue;
            }
        } else {
            REXLOG_ERROR("[tgma translation] in-place: no heap for {:#010x}", e.addr);
            continue;
        }

        // Measure the existing (Japanese) NUL-terminated string.
        size_t old_len = 0;
        while (dst[old_len] != 0) ++old_len;

        // Write the English bytes, then NUL-terminate.
        std::memcpy(dst, e.bytes, e.len);
        dst[e.len] = 0;

        // Zero the remainder of the old field when the English string is shorter.
        for (size_t k = e.len + 1; k < old_len; ++k) dst[k] = 0;

        ++patched;
        REXLOG_DEBUG("[tgma translation] in-place {:#010x} len={} -> {}",
                     e.addr, e.len,
                     std::string_view(reinterpret_cast<const char*>(e.bytes), e.len));
    }

    // --- Relocations (strings that overflow their slot) ---
    for (size_t i = 0; i < kRelocationCount; ++i) {
        const auto& e = kRelocations[i];

        // Allocate a new string on the guest system heap (zeroed by the allocator).
        uint32_t new_addr =
            mem->SystemHeapAlloc(static_cast<uint32_t>(e.len + 1), 0x20);
        if (new_addr == 0) {
            REXLOG_ERROR("[tgma translation] reloc: SystemHeapAlloc failed for {:#010x}",
                         e.orig_addr);
            continue;
        }

        uint8_t* ndst = mem->TranslateVirtual<uint8_t*>(new_addr);
        if (!ndst) {
            REXLOG_ERROR("[tgma translation] reloc: cannot translate new addr {:#010x}",
                         new_addr);
            continue;
        }
        std::memcpy(ndst, e.bytes, e.len);
        ndst[e.len] = 0;

        // Rewrite every pointer cell that referenced the original slot, in
        // big-endian (guest byte order), to point at the new allocation.
        for (size_t k = 0; k < e.ptr_count; ++k) {
            uint8_t* cell = mem->TranslateVirtual<uint8_t*>(e.ptr_cells[k]);
            if (!cell) {
                REXLOG_ERROR("[tgma translation] reloc: cannot translate pointer cell {:#010x}",
                             e.ptr_cells[k]);
                continue;
            }
            write_be32(cell, new_addr);
        }

        ++patched;
        REXLOG_DEBUG("[tgma translation] reloc {:#010x} -> {:#010x} len={} -> {}",
                     e.orig_addr, new_addr, e.len,
                     std::string_view(reinterpret_cast<const char*>(e.bytes), e.len));
    }

    REXLOG_INFO("[tgma translation] English patch applied: {} string(s) patched", patched);
}

}  // namespace tgma_translation
