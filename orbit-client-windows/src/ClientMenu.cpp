#include "ClientMenu.hpp"
#include "Config.hpp"
#include "Style.hpp"

#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/Button.hpp>
#include <algorithm>
#include <cstdlib>

using namespace geode::prelude;

namespace orbit {
    static ClientMenu* s_instance = nullptr;

    // Layout constants for the floating windows
    static constexpr float WINDOW_WIDTH = 150.f;
    static constexpr float WINDOW_GAP = 10.f;
    static constexpr float HEADER_HEIGHT = 22.f;
    static constexpr float ROW_HEIGHT = 20.f;
    static constexpr float PADDING = 5.f;

    // -----------------------------------------------------------------------
    // Opening and closing
    // -----------------------------------------------------------------------

    ClientMenu* ClientMenu::create() {
        auto ret = new ClientMenu();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool ClientMenu::isOpen() {
        return s_instance != nullptr;
    }

    void ClientMenu::toggle() {
        if (s_instance) {
            s_instance->onClose(nullptr);
            return;
        }
        if (!CCDirector::get()->getRunningScene()) return;

        if (auto menu = ClientMenu::create()) {
            menu->show();
        }
    }

    ClientMenu::~ClientMenu() {
        if (s_instance == this) s_instance = nullptr;
    }

    void ClientMenu::onClose(CCObject* sender) {
        if (s_instance == this) s_instance = nullptr;

        // While playing a level the game hides the mouse cursor; put it back
        // the way it was when the menu closes.
        GEODE_DESKTOP(
            auto playLayer = PlayLayer::get();
            if (playLayer && !playLayer->m_isPaused && !playLayer->m_hasCompletedLevel
                && !GameManager::get()->getGameVariable("0024")) {
                PlatformToolbox::hideCursor();
            }
        )

        Popup::onClose(sender);
    }

    // -----------------------------------------------------------------------
    // Building the UI
    // -----------------------------------------------------------------------

    bool ClientMenu::init() {
        auto winSize = CCDirector::get()->getWinSize();

        // The popup covers the whole screen; we draw our own windows on top.
        if (!Popup::init(winSize.width, winSize.height)) return false;
        s_instance = this;

        m_bgSprite->setVisible(false);
        if (m_closeBtn) m_closeBtn->setVisible(false);
        this->setOpacity(80);

        GEODE_DESKTOP(PlatformToolbox::showCursor();)

        auto& config = Config::get();

        // Watermark at the top
        auto title = CCLabelBMFont::create("Orbit Client", "bigFont.fnt");
        title->setScale(0.55f);
        title->setColor(style::ACCENT_3B);
        title->setPosition({ winSize.width / 2.f, winSize.height - 18.f });
        m_mainLayer->addChild(title);

        float totalWidth = WINDOW_WIDTH * 3 + WINDOW_GAP * 2;
        float left = (winSize.width - totalWidth) / 2.f;
        float top = winSize.height - 38.f;
        float y = 0.f;

        // --- Player -------------------------------------------------------
        auto player = this->createWindow("Player", { left, top }, WINDOW_WIDTH, 4, y);
        this->addToggle(player, y, "Noclip", &config.noclip);
        this->addToggle(player, y, "Speedhack", &config.speedhack);
        this->addSpeedRow(player, y);
        this->addToggle(player, y, "Speedhack Audio", &config.speedhackAudio);

        // --- Visual -------------------------------------------------------
        float x2 = left + WINDOW_WIDTH + WINDOW_GAP;
        auto visual = this->createWindow("Visual", { x2, top }, WINDOW_WIDTH, 3, y);
        this->addToggle(visual, y, "Show Hitboxes", &config.showHitboxes);
        this->addToggle(visual, y, "Hitboxes on Death", &config.hitboxesOnDeath, [] {
            if (auto playLayer = PlayLayer::get()) playLayer->updateDebugDrawSettings();
        });
        this->addToggle(visual, y, "Cheat Indicator", &config.cheatIndicator);

        // --- Client -------------------------------------------------------
        float x3 = x2 + WINDOW_WIDTH + WINDOW_GAP;
        auto client = this->createWindow("Client", { x3, top }, WINDOW_WIDTH, 4, y);
        this->addToggle(client, y, "Safe Mode", &config.safeMode);
        this->addButtonRow(client, y, "Keybind & Settings", [] {
            openSettingsPopup(Mod::get());
        });
        this->addTextRow(client, y, "Tab or Esc closes this menu");
        this->addTextRow(client, y, "Safe Mode stops cheated saves");

        return true;
    }

    CCNode* ClientMenu::createWindow(
        char const* title, CCPoint topLeft, float width, int rows, float& contentTop
    ) {
        float height = HEADER_HEIGHT + rows * ROW_HEIGHT + PADDING * 2;

        auto window = CCNode::create();
        window->setContentSize({ width, height });
        window->setPosition({ topLeft.x, topLeft.y - height });
        m_mainLayer->addChild(window);

        auto bg = CCDrawNode::create();
        // drop shadow
        style::drawRoundedRect(bg, { 2.f, -2.f, width, height }, 6.f, style::SHADOW);
        // body
        style::drawRoundedRect(bg, { 0.f, 0.f, width, height }, 6.f, style::PANEL);
        // header: rounded on top, square on the bottom edge
        style::drawRoundedRect(bg, { 0.f, height - HEADER_HEIGHT, width, HEADER_HEIGHT }, 6.f, style::ACCENT);
        style::drawRect(bg, { 0.f, height - HEADER_HEIGHT, width, 6.f }, style::ACCENT);
        window->addChild(bg);

        auto label = CCLabelBMFont::create(title, "bigFont.fnt");
        label->setScale(0.42f);
        label->setPosition({ width / 2.f, height - HEADER_HEIGHT / 2.f });
        window->addChild(label);

        contentTop = height - HEADER_HEIGHT - PADDING;
        return window;
    }

    void ClientMenu::addToggle(
        CCNode* window, float& y, char const* label, bool* value, std::function<void()> onChange
    ) {
        float rowWidth = window->getContentWidth() - 8.f;

        auto row = CCNode::create();
        row->setContentSize({ rowWidth, ROW_HEIGHT });

        auto text = CCLabelBMFont::create(label, "chatFont.fnt");
        text->setAnchorPoint({ 0.f, 0.5f });
        text->setScale(0.7f);
        text->setPosition({ 6.f, ROW_HEIGHT / 2.f });
        row->addChild(text);

        auto toggleSwitch = CCDrawNode::create();
        toggleSwitch->setPosition({ rowWidth - 16.f, ROW_HEIGHT / 2.f });
        style::drawSwitch(toggleSwitch, *value);
        row->addChild(toggleSwitch);

        auto button = Button::createWithNode(row, [value, toggleSwitch, onChange](Button*) {
            *value = !*value;
            style::drawSwitch(toggleSwitch, *value);
            toggleSwitch->runAction(CCSequence::create(
                CCScaleTo::create(0.06f, 1.15f),
                CCScaleTo::create(0.08f, 1.0f),
                nullptr
            ));
            Config::get().save();
            if (onChange) onChange();
        });
        button->setAnimationType(Button::AnimationType::None);
        button->setPosition({ 4.f + rowWidth / 2.f, y - ROW_HEIGHT / 2.f });
        window->addChild(button);

        y -= ROW_HEIGHT;
    }

    void ClientMenu::addSpeedRow(CCNode* window, float& y) {
        float width = window->getContentWidth();
        float centerY = y - ROW_HEIGHT / 2.f;

        auto text = CCLabelBMFont::create("Speed", "chatFont.fnt");
        text->setAnchorPoint({ 0.f, 0.5f });
        text->setScale(0.7f);
        text->setPosition({ 10.f, centerY });
        window->addChild(text);

        auto plus = Button::createWithNode(style::createSmallBox("+"), [this](Button*) {
            this->setSpeed(Config::get().speed + 0.1f);
        });
        plus->setPosition({ width - 14.f, centerY });
        window->addChild(plus);

        m_speedInput = TextInput::create(70.f, "1.00", "chatFont.fnt");
        m_speedInput->setScale(0.6f);
        m_speedInput->setCommonFilter(CommonFilter::UFloat);
        m_speedInput->setMaxCharCount(5);
        m_speedInput->setString(fmt::format("{:.2f}", Config::get().speed));
        m_speedInput->setCallback([](std::string const& str) {
            float value = std::strtof(str.c_str(), nullptr);
            if (value <= 0.f) return;
            auto& config = Config::get();
            config.speed = std::clamp(value, Config::MIN_SPEED, Config::MAX_SPEED);
            config.save();
        });
        m_speedInput->setPosition({ width - 47.f, centerY });
        window->addChild(m_speedInput);

        auto minus = Button::createWithNode(style::createSmallBox("-"), [this](Button*) {
            this->setSpeed(Config::get().speed - 0.1f);
        });
        minus->setPosition({ width - 80.f, centerY });
        window->addChild(minus);

        y -= ROW_HEIGHT;
    }

    void ClientMenu::setSpeed(float speed) {
        auto& config = Config::get();
        // round to 2 decimals so repeated +/- doesn't drift
        speed = std::round(speed * 100.f) / 100.f;
        config.speed = std::clamp(speed, Config::MIN_SPEED, Config::MAX_SPEED);
        config.save();
        if (m_speedInput) {
            m_speedInput->setString(fmt::format("{:.2f}", config.speed));
        }
    }

    void ClientMenu::addTextRow(CCNode* window, float& y, char const* str) {
        auto text = CCLabelBMFont::create(str, "chatFont.fnt");
        text->setAnchorPoint({ 0.f, 0.5f });
        text->setScale(0.55f);
        text->setColor(style::MUTED_3B);
        text->setPosition({ 10.f, y - ROW_HEIGHT / 2.f });
        window->addChild(text);

        y -= ROW_HEIGHT;
    }

    void ClientMenu::addButtonRow(
        CCNode* window, float& y, char const* str, std::function<void()> onClick
    ) {
        float width = window->getContentWidth() - 16.f;

        auto node = CCNode::create();
        node->setContentSize({ width, 15.f });

        auto bg = CCDrawNode::create();
        style::drawRoundedRect(bg, { 0.f, 0.f, width, 15.f }, 4.f, style::CONTROL);
        node->addChild(bg);

        auto text = CCLabelBMFont::create(str, "chatFont.fnt");
        text->setScale(0.6f);
        text->setPosition({ width / 2.f, 7.5f });
        node->addChild(text);

        auto button = Button::createWithNode(node, [onClick](Button*) {
            if (onClick) onClick();
        });
        button->setPosition({ window->getContentWidth() / 2.f, y - ROW_HEIGHT / 2.f });
        window->addChild(button);

        y -= ROW_HEIGHT;
    }
}
