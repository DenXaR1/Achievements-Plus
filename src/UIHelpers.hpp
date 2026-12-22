#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/NineSlice.hpp>
#include <Geode/ui/Scrollbar.hpp>
#include <algorithm>

namespace uihelp {
    // Generously rounded vanilla GD box using geode::NineSlice ("square02b_001.png").
    // Clamps scaleMultiplier automatically so the 9-slice corners never overlap on small boxes.
    inline geode::NineSlice* makeRoundedBox(
        float w,
        float h,
        cocos2d::ccColor3B color,
        GLubyte opacity = 240,
        float scale = 0.50f
    ) {
        auto ns = geode::NineSlice::create("square02b_001.png");
        float safeScale = std::min(scale, std::min(w, h) / 60.f);
        safeScale = std::max(0.05f, safeScale);
        ns->setScaleMultiplier(safeScale);
        ns->setContentSize({w, h});
        ns->setColor(color);
        ns->setOpacity(opacity);
        return ns;
    }

    // Rounded box with a subtle dark outer rim to match vanilla GD bevel/outline styling.
    inline cocos2d::CCNode* makeFramedBox(
        float w,
        float h,
        cocos2d::ccColor3B fillColor,
        cocos2d::ccColor3B borderColor,
        GLubyte fillOpacity = 245,
        GLubyte borderOpacity = 215,
        float scale = 0.52f,
        float borderPad = 1.3f
    ) {
        auto container = cocos2d::CCNode::create();
        container->ignoreAnchorPointForPosition(false);
        container->setAnchorPoint({0.5f, 0.5f});
        container->setContentSize({w, h});

        auto border = makeRoundedBox(
            w,
            h,
            borderColor,
            borderOpacity,
            scale
        );
        border->setPosition({w / 2.f, h / 2.f});
        container->addChild(border);

        float innerW = std::max(1.f, w - borderPad * 2.f);
        float innerH = std::max(1.f, h - borderPad * 2.f);
        float innerScale = scale * (innerH / std::max(1.f, h));
        auto fill = makeRoundedBox(
            innerW,
            innerH,
            fillColor,
            fillOpacity,
            innerScale
        );
        fill->setPosition({w / 2.f, h / 2.f});
        container->addChild(fill);

        return container;
    }

    // Smooth antialiased capsule/pill built from vanilla GD's GJ_progressBar_001.png.
    inline geode::NineSlice* makeCapsule(
        float w,
        float h,
        cocos2d::ccColor3B color,
        GLubyte opacity = 255
    ) {
        static float s_texW = 0.f;
        static float s_texH = 0.f;
        if (s_texW <= 1.f || s_texH <= 1.f) {
            if (auto probe = cocos2d::CCSprite::create("GJ_progressBar_001.png")) {
                auto sz = probe->getContentSize();
                if (sz.width > 1.f && sz.height > 1.f) {
                    s_texW = sz.width;
                    s_texH = sz.height;
                }
            }
            if (s_texW <= 1.f || s_texH <= 1.f) {
                s_texW = 340.f;
                s_texH = 20.f;
            }
        }

        float cap = std::min(s_texH * 0.5f, s_texW * 0.45f);
        auto ns = geode::NineSlice::create(
            "GJ_progressBar_001.png",
            {},
            {0.f, cap, 0.f, cap}
        );
        ns->setScaleMultiplier(h / s_texH);
        ns->setContentSize({std::max(h, w), h});
        ns->setAnchorPoint({0.f, 0.5f});
        ns->setColor(color);
        ns->setOpacity(opacity);
        return ns;
    }

    // Rounded vertical pill accent strip (replaces sharp rectangular accent strips).
    inline geode::NineSlice* makeVerticalPill(
        float w,
        float h,
        cocos2d::ccColor3B color,
        GLubyte opacity = 255
    ) {
        auto pill = makeCapsule(h, w, color, opacity);
        pill->setAnchorPoint({0.5f, 0.5f});
        pill->setRotation(90.f);
        return pill;
    }

    // Vanilla-style outlined pill progress bar (matches GD's Pause Menu / level bar shape).
    // Anchor point is left-center {0.f, 0.5f}.
    inline cocos2d::CCNode* makePillProgressBar(
        float w,
        float h,
        float ratio,
        cocos2d::ccColor3B troughCol,
        cocos2d::ccColor3B fillCol,
        cocos2d::ccColor3B outlineCol = {20, 12, 6},
        GLubyte outlineOpacity = 215,
        GLubyte troughOpacity = 235
    ) {
        ratio = std::clamp(ratio, 0.f, 1.f);

        auto container = cocos2d::CCNode::create();
        container->ignoreAnchorPointForPosition(false);
        container->setAnchorPoint({0.f, 0.5f});
        container->setContentSize({w, h});

        float pad = (h >= 9.f) ? 1.2f : 0.9f;
        auto outline = makeCapsule(w + pad * 2.f, h + pad * 2.f, outlineCol, outlineOpacity);
        outline->setPosition({-pad, h / 2.f});
        container->addChild(outline, 0);

        auto trough = makeCapsule(w, h, troughCol, troughOpacity);
        trough->setPosition({0.f, h / 2.f});
        container->addChild(trough, 1);

        if (ratio > 0.f) {
            float fillW = std::clamp(w * ratio, std::min(w, h * 0.9f), w);
            auto fill = makeCapsule(fillW, h, fillCol, 255);
            fill->setPosition({0.f, h / 2.f});
            container->addChild(fill, 2);
        }

        return container;
    }

    // Rounded stencil node for geode::ScrollLayer's CCClippingNode.
    inline geode::NineSlice* makeScrollStencil(float w, float h, float scaleMultiplier = 0.62f) {
        auto stencil = geode::NineSlice::create("square02b_001.png");
        float safeScale = std::min(scaleMultiplier, std::min(w, h) / 60.f);
        stencil->setScaleMultiplier(std::max(0.05f, safeScale));
        stencil->setContentSize({w, h});
        return stencil;
    }

    // Vanilla GD rounded slider-style scrollbar (slidergroove.png + round gold sliderthumb.png).
    inline geode::Scrollbar* makeVanillaScrollbar(
        CCScrollLayerExt* target,
        cocos2d::CCPoint pos,
        float thumbScale = 0.48f
    ) {
        auto sb = geode::Scrollbar::create(target, geode::Scrollbar::Style::GDSlider);
        if (auto thumb = sb->getThumb()) {
            thumb->setScale(thumbScale);
        }
        sb->setPosition(pos);
        return sb;
    }

    // CCMenu subclass that rejects touches starting outside a scroll viewport node.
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
