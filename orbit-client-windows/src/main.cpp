#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/CCEGLView.hpp>
#include <Geode/cocos/shaders/CCGLProgram.h>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <array>
#include <climits>
#include <cstdio>
#include <string>

using namespace geode::prelude;

namespace {
    constexpr ccColor3B BLUE = {65, 169, 255};
    constexpr ccColor3B TEXT = {228, 240, 255};
    constexpr ccColor3B MUTED = {123, 146, 174};
    constexpr ccColor3B PANEL = {7, 13, 27};
    constexpr ccColor3B CARD = {13, 25, 43};
    constexpr int MENU_Z = INT_MAX - 10;
    constexpr int FEATURE_COUNT = 13;

    CCGLProgram* createOrbitSurfaceShader() {
        static char const* vertex =
            "attribute vec4 a_position;"
            "attribute vec2 a_texCoord;"
            "attribute vec4 a_color;"
            "uniform mat4 CC_MVPMatrix;"
            "varying vec2 v_texCoord;"
            "varying vec4 v_fragmentColor;"
            "void main(){"
            "gl_Position=CC_MVPMatrix*a_position;"
            "v_texCoord=a_texCoord;"
            "v_fragmentColor=a_color;"
            "}";
        static char const* fragment =
            "#ifdef GL_ES\nprecision mediump float;\n#endif\n"
            "uniform sampler2D CC_Texture0;"
            "varying vec2 v_texCoord;"
            "varying vec4 v_fragmentColor;"
            "void main(){"
            "vec4 c=texture2D(CC_Texture0,v_texCoord)*v_fragmentColor;"
            "float scan=0.965+0.035*sin(v_texCoord.y*520.0);"
            "float ring=1.0-smoothstep(0.17,0.24,distance(v_texCoord,vec2(0.78,0.67)));"
            "float wave=0.5+0.5*sin(v_texCoord.x*8.0+v_texCoord.y*5.0);"
            "c.rgb=c.rgb*scan+vec3(0.10,0.42,0.82)*ring*wave*0.10;"
            "gl_FragColor=c;"
            "}";

        auto program = new CCGLProgram();
        if (!program->initWithVertexShaderByteArray(vertex, fragment)) {
            program->release();
            return nullptr;
        }
        program->addAttribute("a_position", kCCVertexAttrib_Position);
        program->addAttribute("a_color", kCCVertexAttrib_Color);
        program->addAttribute("a_texCoord", kCCVertexAttrib_TexCoords);
        if (!program->link()) {
            program->release();
            return nullptr;
        }
        program->updateUniforms();
        return program;
    }

    CCGLProgram* createOrbitBloomShader() {
        static char const* vertex =
            "attribute vec4 a_position;"
            "attribute vec2 a_texCoord;"
            "attribute vec4 a_color;"
            "uniform mat4 CC_MVPMatrix;"
            "varying vec2 v_texCoord;"
            "varying vec4 v_fragmentColor;"
            "void main(){"
            "gl_Position=CC_MVPMatrix*a_position;"
            "v_texCoord=a_texCoord;"
            "v_fragmentColor=a_color;"
            "}";
        static char const* fragment =
            "#ifdef GL_ES\nprecision mediump float;\n#endif\n"
            "uniform sampler2D CC_Texture0;"
            "varying vec2 v_texCoord;"
            "varying vec4 v_fragmentColor;"
            "void main(){"
            "vec4 c=texture2D(CC_Texture0,v_texCoord)*v_fragmentColor;"
            "float edge=min(min(v_texCoord.x,1.0-v_texCoord.x),min(v_texCoord.y,1.0-v_texCoord.y));"
            "float halo=1.0-smoothstep(0.0,0.42,edge);"
            "c.rgb+=vec3(0.06,0.30,0.62)*halo*c.a;"
            "gl_FragColor=c;"
            "}";

        auto program = new CCGLProgram();
        if (!program->initWithVertexShaderByteArray(vertex, fragment)) {
            program->release();
            return nullptr;
        }
        program->addAttribute("a_position", kCCVertexAttrib_Position);
        program->addAttribute("a_color", kCCVertexAttrib_Color);
        program->addAttribute("a_texCoord", kCCVertexAttrib_TexCoords);
        if (!program->link()) {
            program->release();
            return nullptr;
        }
        program->updateUniforms();
        return program;
    }

    bool featureEnabled(char const* key) {
        return Mod::get()->getSavedValue<bool>(key, false);
    }

    void setMouseCursor(bool visible) {
        if (auto view = CCEGLView::get()) view->m_bShouldHideCursor = !visible;
    }

    enum class Page : int { Player, Visuals, Tools, Stats, Info };

    constexpr std::array<char const*, FEATURE_COUNT> KEYS = {
        "ui-noclip", "ui-speedhack", "ui-hitboxes-on-death", "ui-auto-retry",
        "ui-live-hitbox", "ui-fps", "ui-attempts", "ui-timer", "ui-clicks",
        "ui-progress", "ui-position", "ui-practice-tag", "ui-run-status"
    };

    class OrbitClientMenu final : public CCLayer {
    protected:
        CCNode* m_window = nullptr;
        CCMenu* m_navMenu = nullptr;
        CCMenu* m_featureMenu = nullptr;
        CCNode* m_pageContent = nullptr;
        CCScale9Sprite* m_glow = nullptr;
        Page m_page = Page::Player;
        std::array<CCLabelBMFont*, FEATURE_COUNT> m_switchLabels{};
        std::array<CCScale9Sprite*, FEATURE_COUNT> m_switchTracks{};
        std::array<CCLabelBMFont*, 5> m_navLabels{};

        bool init() {
            if (!CCLayer::init()) return false;
            this->setID("orbit-client-menu");
            this->setVisible(false);

            auto size = CCDirector::sharedDirector()->getWinSize();
            m_window = CCNode::create();
            m_window->setPosition({size.width * 0.5f, size.height * 0.5f});
            this->addChild(m_window, 1);

            m_glow = CCScale9Sprite::create("square02_001.png");
            m_glow->setContentSize({574.f, 390.f});
            m_glow->setColor(BLUE);
            m_glow->setOpacity(54);
            if (auto shader = createOrbitBloomShader()) {
                m_glow->setShaderProgram(shader);
                shader->release();
            }
            m_window->addChild(m_glow);
            m_glow->runAction(CCRepeatForever::create(CCSequence::create(
                CCFadeTo::create(1.25f, 92), CCFadeTo::create(1.25f, 38), nullptr
            )));

            auto panel = CCScale9Sprite::create("square02_001.png");
            panel->setContentSize({562.f, 378.f});
            panel->setColor(PANEL);
            panel->setOpacity(250);
            m_window->addChild(panel, 1);

            // Orbit's custom texture is a subtle transparent scanline/grid layer.
            if (auto texture = CCSprite::create("orbit-surface.png"_spr)) {
                texture->setPosition({0.f, 0.f});
                texture->setScaleX(556.f / texture->getContentSize().width);
                texture->setScaleY(372.f / texture->getContentSize().height);
                texture->setOpacity(44);
                if (auto shader = createOrbitSurfaceShader()) {
                    texture->setShaderProgram(shader);
                    shader->release();
                }
                panel->addChild(texture);
            }

            auto headerLine = CCScale9Sprite::create("square02_001.png");
            headerLine->setContentSize({562.f, 2.f});
            headerLine->setColor(BLUE);
            headerLine->setPosition({0.f, 158.f});
            m_window->addChild(headerLine, 2);

            auto sidebar = CCScale9Sprite::create("square02_001.png");
            sidebar->setContentSize({144.f, 300.f});
            sidebar->setColor({9, 20, 38});
            sidebar->setOpacity(255);
            sidebar->setPosition({-202.f, -14.f});
            m_window->addChild(sidebar, 2);

            this->addText(m_window, "ORBIT CLIENT", {-252.f, 135.f}, BLUE, 0.76f, true);
            this->addText(m_window, "GEODE  /  LOCAL TOOLS", {-252.f, 111.f}, MUTED, 0.43f, true);
            this->addText(m_window, "SESSION READY", {167.f, 135.f}, {111, 219, 255}, 0.45f, false);

            m_navMenu = CCMenu::create();
            m_navMenu->setPosition({0.f, 0.f});
            m_window->addChild(m_navMenu, 5);
            this->makeNav("PLAYER", Page::Player, -194.f, 47.f);
            this->makeNav("VISUALS", Page::Visuals, -194.f, 0.f);
            this->makeNav("TOOLS", Page::Tools, -194.f, -47.f);
            this->makeNav("STATS", Page::Stats, -194.f, -94.f);
            this->makeNav("INFO", Page::Info, -194.f, -141.f);

            auto closeLabel = CCLabelBMFont::create("X", "chatFont.fnt");
            closeLabel->setScale(0.66f);
            closeLabel->setColor(TEXT);
            auto closeButton = CCMenuItemSpriteExtra::create(closeLabel, this, menu_selector(OrbitClientMenu::onClose));
            closeButton->setPosition({258.f, 135.f});
            m_navMenu->addChild(closeButton);

            auto shortcut = CCLabelBMFont::create("TAB  MENU     /     ESC  PAUSE", "chatFont.fnt");
            shortcut->setAnchorPoint({0.f, 0.5f});
            shortcut->setScale(0.45f);
            shortcut->setColor({82, 111, 139});
            shortcut->setPosition({-250.f, -173.f});
            m_window->addChild(shortcut, 3);

            this->addEventListener(
                KeybindSettingPressedEventV3(Mod::get(), "menu-key"),
                [this](Keybind const&, bool down, bool repeat, double) {
                    if (down && !repeat) this->toggleMenu();
                }
            );

            this->renderPage();
            return true;
        }

        void addText(CCNode* parent, char const* text, CCPoint pos, ccColor3B color, float scale, bool leftAligned = false) {
            auto label = CCLabelBMFont::create(text, "chatFont.fnt");
            if (leftAligned) label->setAnchorPoint({0.f, 0.5f});
            label->setPosition(pos);
            label->setScale(scale);
            label->setColor(color);
            parent->addChild(label, 4);
        }

        void makeNav(char const* text, Page page, float x, float y) {
            auto index = static_cast<int>(page);
            auto label = CCLabelBMFont::create(text, "chatFont.fnt");
            label->setAnchorPoint({0.f, 0.5f});
            label->setScale(0.56f);
            label->setColor(MUTED);
            auto item = CCMenuItemSpriteExtra::create(label, this, menu_selector(OrbitClientMenu::onNav));
            item->setTag(index);
            item->setPosition({x, y});
            m_navMenu->addChild(item);
            m_navLabels[index] = label;
        }

        void renderPage() {
            if (m_pageContent) m_pageContent->removeFromParent();
            m_pageContent = CCNode::create();
            m_window->addChild(m_pageContent, 3);
            m_pageContent->setScale(0.96f);
            m_pageContent->runAction(CCEaseBackOut::create(CCScaleTo::create(0.14f, 1.f)));
            m_featureMenu = CCMenu::create();
            m_featureMenu->setPosition({0.f, 0.f});
            m_pageContent->addChild(m_featureMenu, 2);
            m_switchLabels.fill(nullptr);
            m_switchTracks.fill(nullptr);

            for (int i = 0; i < 5; ++i) {
                if (m_navLabels[i]) m_navLabels[i]->setColor(i == static_cast<int>(m_page) ? TEXT : MUTED);
            }

            if (m_page == Page::Player) {
                this->addText(m_pageContent, "PLAYER", {-117.f, 119.f}, MUTED, 0.46f, true);
                this->addText(m_pageContent, "Movement and retry controls", {-117.f, 98.f}, TEXT, 0.58f, true);
                this->makeFeatureRow(0, "Noclip", "Skip hazard deaths for local practice", 52.f);
                this->makeFeatureRow(1, "Speedhack", "Run the level at 2x speed", -10.f);
                this->makeFeatureRow(3, "Auto retry", "Restart shortly after a death", -72.f);
                this->addText(m_pageContent, "Cheat tools change the current run.", {-117.f, -168.f}, MUTED, 0.44f, true);
            } else if (m_page == Page::Visuals) {
                this->addText(m_pageContent, "VISUALS", {-117.f, 119.f}, MUTED, 0.46f, true);
                this->addText(m_pageContent, "Collision and screen feedback", {-117.f, 98.f}, TEXT, 0.58f, true);
                this->makeFeatureRow(2, "Hitboxes on death", "Outline the player and hit object", 52.f);
                this->makeFeatureRow(4, "Live player hitbox", "Show the current player bounds", -10.f);
                this->makeFeatureRow(11, "Practice badge", "Mark the run when tools are active", -72.f);
                this->makeFeatureRow(12, "Run status", "Show clean or modified status", -134.f);
            } else if (m_page == Page::Tools) {
                this->addText(m_pageContent, "RUN HUD", {-117.f, 119.f}, MUTED, 0.46f, true);
                this->addText(m_pageContent, "Choose the information shown in-game", {-117.f, 98.f}, TEXT, 0.54f, true);
                this->makeFeatureRow(5, "FPS counter", "Show smoothed frames per second", 52.f);
                this->makeFeatureRow(6, "Attempt count", "Show the level attempt number", -10.f);
                this->makeFeatureRow(7, "Run timer", "Show time spent in this attempt", -72.f);
                this->makeFeatureRow(8, "Click count", "Show recorded input presses", -134.f);
            } else if (m_page == Page::Stats) {
                this->addText(m_pageContent, "PLAYER STATS", {-117.f, 119.f}, MUTED, 0.46f, true);
                this->addText(m_pageContent, "Progress and position readouts", {-117.f, 98.f}, TEXT, 0.54f, true);
                this->makeFeatureRow(10, "Coordinates", "Show the player position", 52.f);
                this->makeFeatureRow(9, "Progress", "Show the game progress percentage", -10.f);
            } else {
                this->addText(m_pageContent, "ABOUT ORBIT", {-117.f, 119.f}, MUTED, 0.46f, true);
                this->addText(m_pageContent, "A compact Geometry Dash client", {-117.f, 82.f}, TEXT, 0.67f, true);
                this->addText(m_pageContent, "TAB opens or closes this panel.", {-117.f, 43.f}, MUTED, 0.52f, true);
                this->addText(m_pageContent, "ESC still opens the normal pause menu.", {-117.f, 17.f}, MUTED, 0.47f, true);
                this->addText(m_pageContent, "The HUD counters are local to this run.", {-117.f, -15.f}, {111, 177, 216}, 0.47f, true);
                this->addText(m_pageContent, "Orbit Client  /  v1.1.0", {-117.f, -48.f}, BLUE, 0.50f, true);
            }
        }

        void makeFeatureRow(int index, char const* title, char const* detail, float y) {
            auto card = CCScale9Sprite::create("square02_001.png");
            card->setContentSize({374.f, 54.f});
            card->setColor(CARD);
            card->setOpacity(255);

            auto titleLabel = CCLabelBMFont::create(title, "chatFont.fnt");
            titleLabel->setAnchorPoint({0.f, 0.5f});
            titleLabel->setScale(0.59f);
            titleLabel->setColor(TEXT);
            titleLabel->setPosition({-174.f, 9.f});
            card->addChild(titleLabel);

            auto detailLabel = CCLabelBMFont::create(detail, "chatFont.fnt");
            detailLabel->setAnchorPoint({0.f, 0.5f});
            detailLabel->setScale(0.40f);
            detailLabel->setColor(MUTED);
            detailLabel->setPosition({-174.f, -12.f});
            card->addChild(detailLabel);

            auto track = CCScale9Sprite::create("square02_001.png");
            track->setContentSize({48.f, 25.f});
            track->setPosition({151.f, 0.f});
            card->addChild(track);
            m_switchTracks[index] = track;

            auto state = CCLabelBMFont::create("OFF", "chatFont.fnt");
            state->setScale(0.43f);
            state->setPosition({151.f, 0.f});
            card->addChild(state, 1);
            m_switchLabels[index] = state;

            auto item = CCMenuItemSpriteExtra::create(card, this, menu_selector(OrbitClientMenu::onFeature));
            item->setTag(100 + index);
            item->setPosition({70.f, y});
            m_featureMenu->addChild(item);
            this->refreshSwitch(index);
        }

        void refreshSwitch(int index) {
            if (!m_switchLabels[index] || !m_switchTracks[index]) return;
            bool enabled = featureEnabled(KEYS[index]);
            m_switchLabels[index]->setString(enabled ? "ON" : "OFF");
            m_switchLabels[index]->setColor(enabled ? ccColor3B{155, 239, 255} : ccColor3B{138, 154, 174});
            m_switchTracks[index]->setColor(enabled ? ccColor3B{10, 93, 145} : ccColor3B{32, 45, 62});
        }

        void toggleMenu() {
            if (!m_window) return;
            if (!this->isVisible()) {
                this->setVisible(true);
                m_window->stopAllActions();
                m_window->setScale(0.90f);
                m_window->setRotation(-1.5f);
                m_window->runAction(CCEaseBackOut::create(CCSpawn::create(
                    CCScaleTo::create(0.22f, 1.f), CCRotateTo::create(0.22f, 0.f), nullptr
                )));
                setMouseCursor(true);
            } else {
                m_window->stopAllActions();
                m_window->runAction(CCSequence::create(
                    CCEaseBackIn::create(CCScaleTo::create(0.12f, 0.94f)),
                    CCCallFunc::create(this, callfunc_selector(OrbitClientMenu::hideAfterClose)),
                    nullptr
                ));
            }
        }

        void hideAfterClose() {
            this->setVisible(false);
            auto play = PlayLayer::get();
            setMouseCursor(play && play->m_isPaused);
        }

        void onNav(CCObject* sender) {
            m_page = static_cast<Page>(sender->getTag());
            this->renderPage();
        }

        void onClose(CCObject*) {
            if (this->isVisible()) this->toggleMenu();
        }

        void onFeature(CCObject* sender) {
            int index = sender->getTag() - 100;
            if (index < 0 || index >= FEATURE_COUNT) return;
            auto key = KEYS[index];
            Mod::get()->setSavedValue<bool>(key, !featureEnabled(key));
            this->refreshSwitch(index);
        }

    public:
        static OrbitClientMenu* create() {
            auto ret = new OrbitClientMenu();
            if (ret->init()) {
                ret->autorelease();
                return ret;
            }
            delete ret;
            return nullptr;
        }
    };

    void addHitboxOutline(CCNode* target, CCRect rect, ccColor4B color) {
        if (!target || rect.size.width <= 0.f || rect.size.height <= 0.f) return;
        constexpr float thickness = 2.f;
        auto addBar = [target, color](float x, float y, float w, float h) {
            auto bar = CCLayerColor::create(color, w, h);
            bar->setPosition({x, y});
            target->addChild(bar);
        };
        addBar(rect.origin.x, rect.origin.y, rect.size.width, thickness);
        addBar(rect.origin.x, rect.getMaxY() - thickness, rect.size.width, thickness);
        addBar(rect.origin.x, rect.origin.y, thickness, rect.size.height);
        addBar(rect.getMaxX() - thickness, rect.origin.y, thickness, rect.size.height);
    }
}

class $modify(OrbitBaseLayer, GJBaseGameLayer) {
    double getModifiedDelta(float dt) {
        auto original = GJBaseGameLayer::getModifiedDelta(dt);
        auto play = PlayLayer::get();
        if (play && static_cast<GJBaseGameLayer*>(play) == static_cast<GJBaseGameLayer*>(this) &&
            featureEnabled("ui-speedhack")) return original * 2.0;
        return original;
    }
};

class $modify(OrbitPlayLayer, PlayLayer) {
    struct Fields {
        CCNode* deathHitboxes = nullptr;
        CCNode* liveBox = nullptr;
        std::array<CCLayerColor*, 4> liveBars{};
        CCLabelBMFont* hud = nullptr;
        float hitboxTimeLeft = 0.f;
        float runSeconds = 0.f;
        float smoothedFps = 0.f;
        float retryTimeLeft = 0.f;
        bool retryQueued = false;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        this->addChild(OrbitClientMenu::create(), MENU_Z);

        auto win = CCDirector::sharedDirector()->getWinSize();
        m_fields->hud = CCLabelBMFont::create("", "chatFont.fnt");
        m_fields->hud->setAnchorPoint({0.f, 1.f});
        m_fields->hud->setPosition({8.f, win.height - 8.f});
        m_fields->hud->setScale(0.46f);
        m_fields->hud->setColor({184, 223, 255});
        m_fields->hud->setZOrder(MENU_Z - 2);
        this->addChild(m_fields->hud, MENU_Z - 2);

        m_fields->liveBox = CCNode::create();
        m_fields->liveBox->setID("orbit-live-hitbox");
        for (auto& bar : m_fields->liveBars) {
            bar = CCLayerColor::create(ccc4(75, 201, 255, 215), 1.f, 1.f);
            m_fields->liveBox->addChild(bar);
        }
        m_fields->liveBox->setVisible(false);
        this->addChild(m_fields->liveBox, MENU_Z - 3);
        return true;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        bool noclip = featureEnabled("ui-noclip");
        bool drawHitboxes = featureEnabled("ui-hitboxes-on-death") && !noclip;
        CCRect playerRect = player ? player->getObjectRect() : CCRectZero;
        CCRect objectRect = object ? object->getObjectRect() : CCRectZero;

        if (noclip) return;
        PlayLayer::destroyPlayer(player, object);

        if (drawHitboxes && player) {
            if (m_fields->deathHitboxes) m_fields->deathHitboxes->removeFromParent();
            auto overlay = CCNode::create();
            overlay->setID("orbit-death-hitboxes");
            this->addChild(overlay, MENU_Z - 1);
            addHitboxOutline(overlay, playerRect, ccc4(61, 226, 255, 245));
            if (object) addHitboxOutline(overlay, objectRect, ccc4(255, 87, 136, 245));
            m_fields->deathHitboxes = overlay;
            m_fields->hitboxTimeLeft = 2.5f;
        }

        if (featureEnabled("ui-auto-retry") && !m_isPracticeMode && !m_fields->retryQueued) {
            m_fields->retryQueued = true;
            m_fields->retryTimeLeft = 0.35f;
        }
    }

    void update(float dt) {
        PlayLayer::update(dt);
        if (dt > 0.f && dt < 1.f) {
            float instant = 1.f / dt;
            m_fields->smoothedFps = m_fields->smoothedFps <= 0.f ? instant : m_fields->smoothedFps * 0.88f + instant * 0.12f;
        }
        if (!m_playerDied && !m_isPaused && dt > 0.f) m_fields->runSeconds += dt;

        if (m_fields->deathHitboxes) {
            m_fields->hitboxTimeLeft -= dt;
            if (m_fields->hitboxTimeLeft <= 0.f) {
                m_fields->deathHitboxes->removeFromParent();
                m_fields->deathHitboxes = nullptr;
            }
        }

        if (featureEnabled("ui-live-hitbox") && m_player1 && !m_player1->m_isDead) {
            auto rect = m_player1->getObjectRect();
            constexpr float thickness = 2.f;
            m_fields->liveBars[0]->setPosition({rect.origin.x, rect.origin.y});
            m_fields->liveBars[0]->setContentSize({rect.size.width, thickness});
            m_fields->liveBars[1]->setPosition({rect.origin.x, rect.getMaxY() - thickness});
            m_fields->liveBars[1]->setContentSize({rect.size.width, thickness});
            m_fields->liveBars[2]->setPosition({rect.origin.x, rect.origin.y});
            m_fields->liveBars[2]->setContentSize({thickness, rect.size.height});
            m_fields->liveBars[3]->setPosition({rect.getMaxX() - thickness, rect.origin.y});
            m_fields->liveBars[3]->setContentSize({thickness, rect.size.height});
            m_fields->liveBox->setVisible(true);
        } else if (m_fields->liveBox) {
            m_fields->liveBox->setVisible(false);
        }

        if (m_fields->retryQueued) {
            m_fields->retryTimeLeft -= dt;
            if (m_fields->retryTimeLeft <= 0.f) {
                m_fields->retryQueued = false;
                m_fields->runSeconds = 0.f;
                this->resetLevel();
            }
        }

        if (m_fields->hud) {
            bool any = false;
            char text[512] = {};
            auto append = [&](char const* line) {
                auto length = std::char_traits<char>::length(text);
                std::snprintf(text + length, sizeof(text) - length, "%s%s", any ? "\n" : "", line);
                any = true;
            };
            char line[128];
            if (featureEnabled("ui-run-status")) {
                bool modified = featureEnabled("ui-noclip") || featureEnabled("ui-speedhack");
                append(modified ? "ORBIT  /  MODIFIED RUN" : "ORBIT  /  CLEAN RUN");
                m_fields->hud->setColor(modified ? ccColor3B{255, 116, 142} : ccColor3B{128, 232, 174});
            } else {
                m_fields->hud->setColor({184, 223, 255});
            }
            if (featureEnabled("ui-practice-tag") && (featureEnabled("ui-noclip") || featureEnabled("ui-speedhack"))) {
                append("LOCAL PRACTICE TOOLS ACTIVE");
            }
            if (featureEnabled("ui-fps")) {
                std::snprintf(line, sizeof(line), "FPS  %.0f", m_fields->smoothedFps);
                append(line);
            }
            if (featureEnabled("ui-attempts")) {
                std::snprintf(line, sizeof(line), "ATTEMPT  %d", m_attempts);
                append(line);
            }
            if (featureEnabled("ui-timer")) {
                int total = static_cast<int>(m_fields->runSeconds);
                std::snprintf(line, sizeof(line), "TIME  %02d:%02d.%d", total / 60, total % 60,
                    static_cast<int>((m_fields->runSeconds - total) * 10.f));
                append(line);
            }
            if (featureEnabled("ui-clicks")) {
                std::snprintf(line, sizeof(line), "CLICKS  %d", m_clicks);
                append(line);
            }
            if (featureEnabled("ui-progress")) {
                std::snprintf(line, sizeof(line), "PROGRESS  %.1f%%", std::clamp(static_cast<double>(m_gameState.m_currentProgress), 0.0, 100.0));
                append(line);
            }
            if (featureEnabled("ui-position") && m_player1) {
                auto pos = m_player1->getPosition();
                std::snprintf(line, sizeof(line), "POS  %.0f / %.0f", pos.x, pos.y);
                append(line);
            }
            m_fields->hud->setString(text);
            m_fields->hud->setVisible(any);
        }
    }

    void pauseGame(bool forcePause) {
        auto menu = this->getChildByID("orbit-client-menu");
        PlayLayer::pauseGame(forcePause);
        if (menu && menu->isVisible()) {
            this->reorderChild(menu, MENU_Z);
            setMouseCursor(true);
        }
    }

    void resetLevel() {
        if (m_fields->deathHitboxes) {
            m_fields->deathHitboxes->removeFromParent();
            m_fields->deathHitboxes = nullptr;
            m_fields->hitboxTimeLeft = 0.f;
        }
        if (m_fields->liveBox) m_fields->liveBox->setVisible(false);
        m_fields->retryQueued = false;
        m_fields->retryTimeLeft = 0.f;
        m_fields->runSeconds = 0.f;
        PlayLayer::resetLevel();
    }

    void onQuit() {
        setMouseCursor(false);
        PlayLayer::onQuit();
    }
};
