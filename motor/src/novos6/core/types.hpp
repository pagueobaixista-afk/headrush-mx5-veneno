// Nova Firmware MX5 — @JOHNSTARCZ (2026)
// Código próprio / stack 100% permissiva (MIT/BSD/Apache-2.0).
// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno

#pragma once

#include <cstdint>

namespace mx5 {

constexpr uint32_t kSampleRate    = 48000;
constexpr uint32_t kBlockSize     = 48;     // 1.0 ms @ 48 kHz
constexpr uint32_t kScreenW       = 800;
constexpr uint32_t kScreenH       = 480;
constexpr uint32_t kMaxSlots      = 10;
constexpr uint32_t kMaxParams     = 14;
constexpr uint32_t kMaxSnapshots  = 4;

enum class InstrumentMode : uint8_t {
    Bass = 0,
    Guitar = 1
};

enum class UiMode : uint8_t {
    Easy = 0,
    Pro = 1
};

enum class RoutingMode : uint8_t {
    Series = 0,
    DualParallel = 1,
    DualCrossover = 2 // Linkwitz-Riley 4a ordem (fase coerente)
};

enum class CommandType : uint8_t {
    None = 0,
    SetBypass,
    SetParam,
    SetMasterGain,
    SetRouting,
    SetSplitFreq,
    SetPathBMix,
    SetPathBInvert,
    SetInstrumentMode,
    SetInputActivePad,
    SetTunerActive,
    LoadSnapshot,
    SetSlotEffect,
    SetMonitorMode,   // flag: 1 = sem caixa (amp de palco), 0 = igual à saída principal
    SetGlobalLowCut,  // value em Hz (0 = desligado)
    SetGlobalHighCut, // value em Hz (0 = desligado)
    LooperMain,       // grava / toca / soma camada
    LooperStop,
    LooperUndo,
    LooperClear,
    LooperLevel       // value 0..1
};

struct AudioCommand {
    CommandType type  = CommandType::None;
    uint8_t     slot  = 0;
    uint8_t     param = 0;
    uint8_t     flag  = 0;
    float       value = 0.0f;
    void*       ptr   = nullptr;
};

struct SnapshotState {
    char        name[16]               = "SNAP 1";
    RoutingMode routing                = RoutingMode::Series;
    float       split_hz               = 120.0f;
    float       path_b_mix             = 0.50f;
    uint8_t     path_b_invert          = 0;
    float       focus_x                = 0.50f; // Focus XY é de cada cena
    float       focus_y                = 0.50f;
    float       punch                  = 0.50f;
    uint8_t     enabled[kMaxSlots]{};
    float       params[kMaxSlots][kMaxParams]{};
};

struct TunerSnapshot {
    float   freq_hz    = 0.0f;
    float   cents      = 0.0f;   // -50 .. +50
    int8_t  midi_note  = -1;     // ex: 23 = B0, 28 = E1, 40 = E2
    uint8_t locked     = 0;
    char    note_name[6] = "--";
};

inline constexpr const char* kNovaVersion = "0.9.3 teste (23/12/2026)";

struct MeterSnapshot {
    float          in_peak_db      = -96.0f;
    float          out_peak_db     = -96.0f;
    float          block_us_avg    = 0.0f;
    float          block_us_max    = 0.0f;
    uint32_t       blocks_done     = 0;
    uint32_t       nan_clamped     = 0;
    uint8_t        limiter_hit     = 0;
    uint8_t        active_snapshot = 0;
    InstrumentMode instrument      = InstrumentMode::Bass;
    RoutingMode    routing         = RoutingMode::DualCrossover;
    TunerSnapshot  tuner{};
    uint8_t  loop_state = 0;  // LoopState
    uint8_t  loop_layer = 0;  // há camada para desfazer
    float    loop_len_s = 0.0f;
    float    loop_pos   = 0.0f; // 0..1
};

enum class SlotCategory : uint8_t {
    Gate = 0,
    Comp,
    Pitch,
    Drive,
    Amp,
    Cab,
    Mod,
    Eq,
    Reverb
};

struct SlotInfo {
    const char*  label    = "EMPTY";
    SlotCategory category = SlotCategory::Eq;
    bool         enabled  = true;
};

} // namespace mx5
