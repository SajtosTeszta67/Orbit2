#include "ClientMenu.hpp"
#include "Config.hpp"
#include "Style.hpp"

#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

$on_mod(Loaded) {
    orbit::Config::get().load();

    // Tab (or whatever key the player picks in the mod settings) opens the menu.
    listenForKeybindSettingPresses("menu-key", [](Keybind const&, bool down, bool repeat, double) {
        if (down && !repeat) {
            orbit::ClientMenu::toggle();
        }
    });
}

static CCMenuItemSpriteExtra* createOpenButton(float size) {
    auto button = CCMenuItemExt::createSpriteExtra(orbit::style::createIcon(size), [](auto) {
        orbit::ClientMenu::toggle();
    });
    button->setID("open-button"_spr);
    return button;
}

// Button on the main menu (bottom row)
class $modify(OrbitMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        if (!Mod::get()->getSettingValue<bool>("show-menu-buttons")) return true;

        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(createOpenButton(40.f));
            menu->updateLayout();
        }
        return true;
    }
};

// Button in the pause menu (top left corner)
class $modify(OrbitPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (!Mod::get()->getSettingValue<bool>("show-menu-buttons")) return;

        auto winSize = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setID("orbit-menu"_spr);
        menu->setPosition({ 28.f, winSize.height - 28.f });
        menu->addChild(createOpenButton(30.f));
        this->addChild(menu, 10);
    }
};
