#pragma once

#include <Geode/Geode.hpp>
#include <cmath>
#include <vector>

// Colors and drawing helpers for the Orbit Client look.
// Change ACCENT to recolor the whole menu.
namespace orbit::style {
    inline cocos2d::ccColor4F rgba(int r, int g, int b, int a = 255) {
        return { r / 255.f, g / 255.f, b / 255.f, a / 255.f };
    }

    inline const cocos2d::ccColor4F ACCENT  = rgba(139, 92, 246);
    inline const cocos2d::ccColor3B ACCENT_3B = { 167, 139, 250 };
    inline const cocos2d::ccColor4F PANEL   = rgba(22, 22, 28, 238);
    inline const cocos2d::ccColor4F SHADOW  = rgba(0, 0, 0, 90);
    inline const cocos2d::ccColor4F CONTROL = rgba(52, 52, 64);
    inline const cocos2d::ccColor4F SWITCH_OFF = rgba(70, 70, 82);
    inline const cocos2d::ccColor4F WHITE   = rgba(255, 255, 255);
    inline const cocos2d::ccColor3B MUTED_3B = { 150, 150, 165 };

    inline void drawRect(cocos2d::CCDrawNode* node, cocos2d::CCRect rect, cocos2d::ccColor4F color) {
        cocos2d::CCPoint points[4] = {
            { rect.getMinX(), rect.getMinY() },
            { rect.getMaxX(), rect.getMinY() },
            { rect.getMaxX(), rect.getMaxY() },
            { rect.getMinX(), rect.getMaxY() },
        };
        node->drawPolygon(points, 4, color, 0.f, { 0.f, 0.f, 0.f, 0.f });
    }

    inline void drawRoundedRect(
        cocos2d::CCDrawNode* node, cocos2d::CCRect rect, float radius, cocos2d::ccColor4F color
    ) {
        constexpr float PI = 3.14159265f;
        constexpr int SEGMENTS = 6;
        radius = std::min(radius, std::min(rect.size.width, rect.size.height) / 2.f);

        std::vector<cocos2d::CCPoint> points;
        points.reserve((SEGMENTS + 1) * 4);

        auto corner = [&](float cx, float cy, float startDegrees) {
            for (int i = 0; i <= SEGMENTS; i++) {
                float angle = (startDegrees + 90.f * i / SEGMENTS) * PI / 180.f;
                points.push_back({ cx + std::cos(angle) * radius, cy + std::sin(angle) * radius });
            }
        };
        corner(rect.getMaxX() - radius, rect.getMinY() + radius, -90.f); // bottom right
        corner(rect.getMaxX() - radius, rect.getMaxY() - radius, 0.f);   // top right
        corner(rect.getMinX() + radius, rect.getMaxY() - radius, 90.f);  // top left
        corner(rect.getMinX() + radius, rect.getMinY() + radius, 180.f); // bottom left

        node->drawPolygon(
            points.data(), static_cast<unsigned int>(points.size()),
            color, 0.f, { 0.f, 0.f, 0.f, 0.f }
        );
    }

    // Pill-shaped on/off switch, drawn around the node's origin.
    inline void drawSwitch(cocos2d::CCDrawNode* node, bool on) {
        node->clear();
        node->drawSegment({ -7.f, 0.f }, { 7.f, 0.f }, 6.f, on ? ACCENT : SWITCH_OFF);
        node->drawDot({ on ? 7.f : -7.f, 0.f }, 4.5f, WHITE);
    }

    // Small square button with a symbol in it (used for - and +).
    inline cocos2d::CCNode* createSmallBox(char const* symbol) {
        auto node = cocos2d::CCNode::create();
        node->setContentSize({ 15.f, 15.f });

        auto bg = cocos2d::CCDrawNode::create();
        drawRoundedRect(bg, { 0.f, 0.f, 15.f, 15.f }, 4.f, CONTROL);
        node->addChild(bg);

        auto label = cocos2d::CCLabelBMFont::create(symbol, "bigFont.fnt");
        label->setScale(0.4f);
        label->setPosition({ 7.5f, 8.f });
        node->addChild(label);

        return node;
    }

    // Round "orbit" icon used for the main menu / pause menu buttons.
    inline cocos2d::CCNode* createIcon(float size) {
        auto node = cocos2d::CCNode::create();
        node->setContentSize({ size, size });

        auto draw = cocos2d::CCDrawNode::create();
        float c = size / 2.f;
        drawRoundedRect(draw, { 0.f, 0.f, size, size }, size * 0.25f, PANEL);
        draw->drawDot({ c, c }, size * 0.30f, ACCENT);
        draw->drawDot({ c, c }, size * 0.19f, PANEL);
        draw->drawDot({ c + size * 0.21f, c + size * 0.21f }, size * 0.08f, WHITE);
        node->addChild(draw);

        return node;
    }
}
