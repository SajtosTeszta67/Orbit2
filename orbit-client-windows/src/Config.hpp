#pragma once

#include <cmath>

namespace orbit {
    // All of the menu's toggles live here. They are saved between game launches.
    struct Config {
        // Player
        bool noclip = false;
        bool speedhack = false;
        bool speedhackAudio = true;
        float speed = 1.0f;

        // Visual
        bool showHitboxes = false;
        bool hitboxesOnDeath = true;
        bool cheatIndicator = true;

        // Client
        bool safeMode = true;

        static constexpr float MIN_SPEED = 0.05f;
        static constexpr float MAX_SPEED = 10.0f;

        static Config& get();

        void load();
        void save() const;

        // Speed the game should actually run at right now.
        float activeSpeed() const {
            return speedhack ? speed : 1.0f;
        }

        // True when a hack that gives an unfair advantage is on.
        bool isCheating(bool inPracticeMode) const {
            return noclip
                || std::fabs(activeSpeed() - 1.0f) > 0.001f
                || (showHitboxes && !inPracticeMode);
        }
    };
}
