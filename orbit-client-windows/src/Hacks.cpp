#include "Config.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;
using orbit::Config;

// ---------------------------------------------------------------------------
// Speedhack
// The scheduler drives every update in the game, so scaling its delta time
// speeds up (or slows down) everything at once.
// ---------------------------------------------------------------------------

static void applyAudioSpeed(float speed) {
    static float s_lastPitch = 1.0f;
    if (std::fabs(speed - s_lastPitch) < 0.0001f) return;

    auto engine = FMODAudioEngine::sharedEngine();
    if (!engine || !engine->m_globalChannel) return;

    engine->m_globalChannel->setPitch(speed);
    s_lastPitch = speed;
}

class $modify(OrbitScheduler, CCScheduler) {
    void update(float dt) {
        auto& config = Config::get();
        float speed = config.activeSpeed();

        applyAudioSpeed(config.speedhack && config.speedhackAudio ? speed : 1.0f);

        CCScheduler::update(dt * speed);
    }
};

// ---------------------------------------------------------------------------
// Noclip, hitboxes, safe mode and the cheat indicator
// ---------------------------------------------------------------------------

class $modify(OrbitPlayLayer, PlayLayer) {
    struct Fields {
        // A hack was used during the current attempt.
        bool m_cheatedThisAttempt = false;
        // Safe mode switched the level into test mode (so nothing gets saved).
        bool m_forcedTestMode = false;
        bool m_originalTestMode = false;
        // We turned hitbox drawing on ourselves.
        bool m_forcedHitboxes = false;
        bool m_deathHitboxes = false;
        // Little dot in the corner: green = legit, red = cheated this attempt.
        CCDrawNode* m_indicator = nullptr;
        int m_indicatorState = -1;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        auto indicator = CCDrawNode::create();
        indicator->setID("cheat-indicator"_spr);
        indicator->setZOrder(10000);
        this->addChild(indicator);
        m_fields->m_indicator = indicator;

        return true;
    }

    bool cheatingNow() {
        return Config::get().isCheating(m_isPracticeMode);
    }

    // Puts hitbox drawing back to whatever the game itself wants.
    void restoreDebugDraw() {
        this->updateDebugDrawSettings();
        if (!m_isDebugDrawEnabled && m_debugDrawNode) {
            m_debugDrawNode->clear();
        }
    }

    void enableDebugDraw() {
        m_isDebugDrawEnabled = true;
        if (m_debugDrawNode) m_debugDrawNode->setVisible(true);
        this->updateDebugDraw();
    }

    // The game has its own "hitboxes on death" flag; switch it on when the
    // menu option is enabled. Called by the game whenever its settings change.
    void updateDebugDrawSettings() {
        PlayLayer::updateDebugDrawSettings();
        if (Config::get().hitboxesOnDeath) {
            m_hitboxesOnDeath = true;
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        auto& config = Config::get();

        // Noclip: ignore deaths. The anticheat spike must still go through,
        // otherwise the game notices that deaths are being blocked.
        if (config.noclip && object != m_anticheatSpike) {
            return;
        }

        PlayLayer::destroyPlayer(player, object);

        // Fallback for hitboxes on death in case the game's own flag
        // didn't draw anything (for example outside practice mode).
        if (config.hitboxesOnDeath && player && player->m_isDead && !m_isDebugDrawEnabled) {
            m_fields->m_deathHitboxes = true;
            this->enableDebugDraw();
        }
    }

    void resetLevel() {
        auto fields = m_fields.self();

        // New attempt: if no hacks are on any more, this attempt counts again.
        if (!this->cheatingNow()) {
            fields->m_cheatedThisAttempt = false;
            if (fields->m_forcedTestMode) {
                m_isTestMode = fields->m_originalTestMode;
                fields->m_forcedTestMode = false;
            }
        }

        PlayLayer::resetLevel();

        if (fields->m_deathHitboxes) {
            fields->m_deathHitboxes = false;
            if (!fields->m_forcedHitboxes) this->restoreDebugDraw();
        }
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto& config = Config::get();
        auto fields = m_fields.self();

        // Safe mode: once a hack is used, the attempt can't save progress.
        if (this->cheatingNow()) {
            fields->m_cheatedThisAttempt = true;
        }
        if (config.safeMode && fields->m_cheatedThisAttempt && !fields->m_forcedTestMode) {
            fields->m_originalTestMode = m_isTestMode;
            m_isTestMode = true;
            fields->m_forcedTestMode = true;
        }

        // Show hitboxes all the time.
        if (config.showHitboxes) {
            fields->m_forcedHitboxes = true;
            this->enableDebugDraw();
        }
        else if (fields->m_forcedHitboxes) {
            fields->m_forcedHitboxes = false;
            if (!fields->m_deathHitboxes) this->restoreDebugDraw();
        }

        this->updateIndicator();
    }

    void updateIndicator() {
        auto fields = m_fields.self();
        if (!fields->m_indicator) return;

        int state = 0;
        if (Config::get().cheatIndicator) {
            state = fields->m_cheatedThisAttempt ? 2 : 1;
        }
        if (state == fields->m_indicatorState) return;
        fields->m_indicatorState = state;

        fields->m_indicator->clear();
        if (state == 0) return;

        ccColor4F color = state == 2
            ? ccColor4F{ 0.95f, 0.27f, 0.32f, 1.0f }
            : ccColor4F{ 0.30f, 0.85f, 0.45f, 1.0f };
        fields->m_indicator->drawDot({ 10.0f, 10.0f }, 4.0f, color);
    }
};
