#include "Config.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>

using namespace geode::prelude;

namespace orbit {
    Config& Config::get() {
        static Config instance;
        return instance;
    }

    void Config::load() {
        auto mod = Mod::get();
        noclip          = mod->getSavedValue<bool>("noclip", false);
        speedhack       = mod->getSavedValue<bool>("speedhack", false);
        speedhackAudio  = mod->getSavedValue<bool>("speedhack-audio", true);
        speed           = std::clamp(mod->getSavedValue<float>("speed", 1.0f), MIN_SPEED, MAX_SPEED);
        showHitboxes    = mod->getSavedValue<bool>("show-hitboxes", false);
        hitboxesOnDeath = mod->getSavedValue<bool>("hitboxes-on-death", true);
        cheatIndicator  = mod->getSavedValue<bool>("cheat-indicator", true);
        safeMode        = mod->getSavedValue<bool>("safe-mode", true);
    }

    void Config::save() const {
        auto mod = Mod::get();
        mod->setSavedValue<bool>("noclip", noclip);
        mod->setSavedValue<bool>("speedhack", speedhack);
        mod->setSavedValue<bool>("speedhack-audio", speedhackAudio);
        mod->setSavedValue<float>("speed", speed);
        mod->setSavedValue<bool>("show-hitboxes", showHitboxes);
        mod->setSavedValue<bool>("hitboxes-on-death", hitboxesOnDeath);
        mod->setSavedValue<bool>("cheat-indicator", cheatIndicator);
        mod->setSavedValue<bool>("safe-mode", safeMode);
    }
}
