#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <functional>

namespace orbit {
    class ClientMenu : public geode::Popup {
    public:
        static ClientMenu* create();
        static void toggle();
        static bool isOpen();

        void onClose(cocos2d::CCObject* sender) override;

    protected:
        ~ClientMenu();
        bool init();

        // Builds one floating window. Returns the window node; `contentTop` is
        // the y position (inside the window) where the first row should go.
        cocos2d::CCNode* createWindow(
            char const* title, cocos2d::CCPoint topLeft, float width, int rows, float& contentTop
        );

        void addToggle(
            cocos2d::CCNode* window, float& y, char const* label,
            bool* value, std::function<void()> onChange = nullptr
        );
        void addSpeedRow(cocos2d::CCNode* window, float& y);
        void addTextRow(cocos2d::CCNode* window, float& y, char const* text);
        void addButtonRow(
            cocos2d::CCNode* window, float& y, char const* text, std::function<void()> onClick
        );

        void setSpeed(float speed);

        geode::TextInput* m_speedInput = nullptr;
    };
}
