#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/NineSlice.hpp>

namespace uihelp {
    // Helper: create a crisp rounded CCScale9Sprite that can be arbitrarily small
    // (square02b_001.png has a minimum 9-slice size of ~60pt at scale 1.0)
    inline cocos2d::extension::CCScale9Sprite* makeRoundedBox(
        float w,
        float h,
        cocos2d::ccColor3B color,
        GLubyte opacity = 235,
        float scale = 0.35f
    ) {
        auto spr = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
        spr->setContentSize({w / scale, h / scale});
        spr->setScale(scale);
        spr->setColor(color);
        spr->setOpacity(opacity);
        return spr;
    }

    // Helper: create a pixel-exact flat rectangle using CCLayerColor
    inline cocos2d::CCLayerColor* makeRect(
        float w,
        float h,
        cocos2d::ccColor3B color,
        GLubyte opacity = 255
    ) {
        auto rect = cocos2d::CCLayerColor::create({color.r, color.g, color.b, opacity}, w, h);
        rect->ignoreAnchorPointForPosition(false);
        rect->setAnchorPoint({0.f, 0.5f});
        return rect;
    }

    // Helper: rounded stencil node for geode::ScrollLayer's CCClippingNode
    inline geode::NineSlice* makeScrollStencil(float w, float h, float scaleMultiplier = 0.30f) {
        auto stencil = geode::NineSlice::create("square02b_001.png");
        stencil->setScaleMultiplier(scaleMultiplier);
        stencil->setContentSize({w, h});
        return stencil;
    }

    // CCMenu subclass that rejects touches starting outside a scroll viewport node
    class ClippedMenu : public cocos2d::CCMenu {
    protected:
        cocos2d::CCNode* m_clipNode = nullptr;

    public:
        static ClippedMenu* create(cocos2d::CCNode* clipNode) {
            auto ret = new ClippedMenu();
            if (ret && ret->init()) {
                ret->m_clipNode = clipNode;
                ret->autorelease();
                return ret;
            }
            delete ret;
            return nullptr;
        }

        bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override {
            if (m_clipNode) {
                auto local = m_clipNode->convertToNodeSpace(touch->getLocation());
                auto size = m_clipNode->getContentSize();
                if (!cocos2d::CCRect{0.f, 0.f, size.width, size.height}.containsPoint(local)) {
                    return false;
                }
            }
            return cocos2d::CCMenu::ccTouchBegan(touch, event);
        }
    };
}
