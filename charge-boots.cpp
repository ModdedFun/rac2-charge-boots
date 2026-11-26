// SPDX-License-Identifier: GPL-3.0-or-later
#include "openrac/games/rac2.hpp"
#include "openrac/mod.hpp"
#include <array>
#include <cstdint>
#include <memory>

namespace {

constexpr openrac::gaddr kAction = 0x2294;
constexpr int kCharge = 0x7B;
constexpr openrac::gaddr kTargetSpeed = 0x1B0;
constexpr openrac::gaddr kSpeed = 0x1B4;
constexpr openrac::gaddr kActionAge = 0x1B8;
constexpr openrac::gaddr kChargeStickX = 0x9F8;
constexpr openrac::gaddr kStickMagnitude = 0x24B8;
constexpr openrac::gaddr kFiringAnimation = 0x22B8;
constexpr openrac::gaddr kAnimationItem = 0x24B4;
constexpr int kHoverbomb = 25;
constexpr auto kHoverbombSetting = "hoverbomb_gun";

struct Disc {
    const char* version;
    openrac::gaddr hero;
    openrac::gaddr hoverbomb_offset;
    const char* rotate;
    const char* cancel_item_animation;
    int cruise_age;
    float launch_speed;
    float cruise_speed;
    float extra_turn;
};

// Charge speed and turn are measured per game tick. PAL runs at 50 Hz, and NTSC at 60 Hz.
constexpr Disc kDiscs[] = {
    {"pal",   0x00189EA0, 0x001AFF20, "func_L00_002B3CE8", "func_L00_002AF6C0", 50, 0.6f, 0.23000002f, 0.0345f},
    {"ntsc",  0x00189E20, 0x001AFEF0, "func_L00_002B3DC0", "func_L00_002AF7D0", 60, 0.5f, 0.19166668f, 0.02875f},
    {"ntsc2", 0x00189E20, 0x001AFEA0, "func_L00_002B3EC8", "func_L00_002AF848", 60, 0.5f, 0.19166668f, 0.02875f},
};

struct HoverbombMuzzle {
    void raise(const openrac::Mod& mod, openrac::gaddr hero, openrac::gaddr offset_address) {
        const auto memory = mod.memory();
        if (address || memory.read<int>(hero + 0x1248) != kHoverbomb ||
            !mod.setting<bool>(kHoverbombSetting)) {
            return;
        }
        const auto gun = memory.read<openrac::gaddr>(hero + 0x1220);
        if (!gun || memory.read<std::uint8_t>(gun + 0x20) != 2) return;
        const auto vars = memory.read<openrac::gaddr>(gun + 0x68);
        if (memory.read<std::int16_t>(vars + 0xC) != 1) return;

        // The gun spawns on the next decrement. Raise its muzzle out of the charge pose
        // along world Z, expressed in the gun's basis. Restore the offset after this tick.
        address = mod.relocate_level(0, offset_address);
        level = mod.loaded_level();
        original = memory.read<std::array<float, 4>>(address);
        auto offset = original;
        for (int axis = 0; axis < 3; ++axis) {
            offset[axis] += 0.65f * memory.read<float>(gun + 0xC8 + 16 * axis);
        }
        memory.write(address, offset);
    }

    void restore(const openrac::Mod& mod) {
        if (!address) return;
        if (mod.loaded_level() == level) mod.memory().write(address, original);
        address = 0;
    }

    openrac::gaddr address = 0;
    int level = -1;
    std::array<float, 4> original{};
};

const char* firing_setting(int item) {
    switch (item) {
        case 12: return "bomb_glove";
        case 17: return "decoy_glove";
        case 18: return "tesla_claw";
        case 23: return "pulse_rifle";
        case kHoverbomb: return kHoverbombSetting;
        case 26: return "blitz_gun";
        case 27: return "minirocket_tube";
        case 30: return "lancer";
        case 32: return "spiderbot_glove";
        case 37: return "bouncer";
        case 41: return "miniturret_glove";
        case 42: return "gravity_bomb";
        case 43: return "zodiac";
        case 44: return "ryno_ii";
        default: return nullptr;
    }
}

void install_hooks(openrac::Mod& mod, Disc disc) {
    const auto rotate = mod.required_function<void (*)(float, float, float)>(disc.rotate);
    const auto cancel_item_animation = mod.required_function<void (*)()>(disc.cancel_item_animation);
    const auto hoverbomb = std::make_shared<HoverbombMuzzle>();
    mod.on_frame([&mod, hoverbomb] { hoverbomb->restore(mod); });
    mod.hook<openrac::rac2::Hero_ApproachSpeed>([&mod, disc, rotate, cancel_item_animation, hoverbomb](auto original, float up, float down) {
        const auto hero = mod.relocate(disc.hero);
        const auto memory = mod.memory();
        if (memory.read<int>(hero + kAction) == kCharge) {
            // The native charge smooths the stick before this hook and computes velocity after it.
            const float magnitude = memory.read<float>(hero + kStickMagnitude);
            if (magnitude > 0.2f) {
                const float steer = memory.read<float>(hero + kChargeStickX);
                rotate(0.0f, 0.0f, disc.extra_turn * steer * magnitude);
            }
            // Require a finished burst and speed above cruise before replacing the cruise target.
            if (memory.read<float>(hero + kTargetSpeed) == disc.cruise_speed &&
                memory.read<int>(hero + kActionAge) >= disc.cruise_age &&
                memory.read<float>(hero + kSpeed) > disc.cruise_speed) {
                memory.write(hero + kTargetSpeed, disc.launch_speed);
            }
            if (memory.read<std::uint8_t>(hero + kFiringAnimation)) {
                const auto* setting = firing_setting(memory.read<int>(hero + kAnimationItem));
                if (setting && mod.setting<bool>(setting)) {
                    // The charge exits on this animation. Weapon updates own their shots and ammo.
                    cancel_item_animation();
                }
            }
            hoverbomb->raise(mod, hero, disc.hoverbomb_offset);
        }
        original(up, down);
    });
}

void load(openrac::Mod& mod) {
    if (mod.game() == "rac2") {
        for (const auto& disc : kDiscs) {
            if (mod.version() == disc.version) {
                install_hooks(mod, disc);
                return;
            }
        }
    }
    throw openrac::Error("Charge Boots requires Going Commando PAL or NTSC-U");
}

}  // namespace

OPENRAC_MOD_CPP("rac2-charge-boots", "0.2.0", load)
