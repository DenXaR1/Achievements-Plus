#include "AchievementCard.hpp"

#include <algorithm>

using namespace geode::prelude;

namespace {
    // Helper: create a crisp rounded CCScale9Sprite that can be arbitrarily small
    // (square02b_001.png has a minimum 9-slice size of ~60pt at scale 1.0)
    CCScale9Sprite* makeRoundedBox(float w, float h, ccColor3B color, GLubyte opacity = 235, float scale = 0.35f) {
        auto spr = CCScale9Sprite::create("square02b_001.png");
        spr->setContentSize({w / scale, h / scale});
        spr->setScale(scale);
        spr->setColor(color);
        spr->setOpacity(opacity);
        return spr;
    }

    // Helper: create a pixel-exact flat rectangle using CCLayerColor
    CCLayerColor* makeRect(float w, float h, ccColor3B color, GLubyte opacity = 255) {
        auto rect = CCLayerColor::create({color.r, color.g, color.b, opacity}, w, h);
        rect->ignoreAnchorPointForPosition(false);
        rect->setAnchorPoint({0.f, 0.5f});
        return rect;
    }

    CCNode* buildRewardNode(const AchievementEntry& entry, bool usePlayerColors) {
        auto gm = GameManager::sharedState();

        if (entry.isCoinOnly) {
            auto coin = CCSprite::createWithSpriteFrameName("secretCoinUI_001.png");
            if (!coin) coin = CCSprite::createWithSpriteFrameName("secretCoin_01_001.png");
            if (coin) {
                if (!entry.isEarned) {
                    coin->setColor({150, 150, 150});
                    auto lock = CCSprite::createWithSpriteFrameName("GJ_lock_001.png");
                    if (lock) {
                        lock->setScale(0.62f);
                        lock->setPosition(coin->getContentSize() / 2);
                        coin->addChild(lock);
                    }
                }
                return coin;
            }
        }

        GJItemIcon* icon = nullptr;
        if (entry.isEarned) {
            bool isIcon = achdata::isPlayerIconUnlockType(entry.unlockType);
            ccColor3B c1 = {175, 175, 175};
            ccColor3B c2 = {255, 255, 255};
            ccColor3B glow = {255, 255, 255};

            if (usePlayerColors && gm) {
                c1 = gm->colorForIdx(gm->getPlayerColor());
                c2 = gm->colorForIdx(gm->getPlayerColor2());
                glow = gm->colorForIdx(gm->getPlayerGlowColor());
            }

            icon = GJItemIcon::create(entry.unlockType, entry.rewardID, c1, c2, isIcon, false, false, glow);
            if (icon && usePlayerColors && gm && gm->m_playerGlow) {
                for (auto child : CCArrayExt<CCNode*>(icon->getChildren())) {
                    if (auto sp = typeinfo_cast<SimplePlayer*>(child)) {
                        sp->setGlowOutline(glow);
                    }
                }
            }
        } else {
            icon = GJItemIcon::createBrowserItem(entry.unlockType, entry.rewardID);
            if (icon) {
                auto lock = CCSprite::createWithSpriteFrameName("GJ_lock_001.png");
                if (lock) {
                    lock->setScale(0.62f);
                    lock->setPosition(icon->getContentSize() / 2);
                    lock->setZOrder(5);
                    icon->addChild(lock);
                }
            }
        }

        return icon;
    }
}

AchievementCard* AchievementCard::create(
    const AchievementEntry& entry,
    float width,
    float height,
    bool compact,
    bool showCategoryTag,
    bool showStatProgress,
    bool usePlayerColors
) {
    auto ret = new AchievementCard();
    if (ret && ret->init(entry, width, height, compact, showCategoryTag, showStatProgress, usePlayerColors)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool AchievementCard::init(
    const AchievementEntry& entry,
    float width,
    float height,
    bool compact,
    bool showCategoryTag,
    bool showStatProgress,
    bool usePlayerColors
) {
    if (!CCNode::init()) return false;

    m_entry = entry;
    this->setContentSize({width, height});
    this->setAnchorPoint({0.f, 0.f});

    // Rounded card background (scaled down so 9-slice never overflows)
    auto bg = makeRoundedBox(
        width,
        height,
        m_entry.isEarned ? ccc3(34, 78, 54) : ccc3(30, 40, 64),
        m_entry.isEarned ? 240 : 230,
        0.35f
    );
    bg->setPosition({width / 2.f, height / 2.f});
    this->addChild(bg);

    // Pixel-exact left status accent strip
    auto strip = makeRect(
        3.f,
        height - 10.f,
        m_entry.isEarned ? ccc3(110, 235, 130) : ccc3(95, 145, 225),
        245
    );
    strip->setPosition({3.f, height / 2.f});
    this->addChild(strip);

    // Icon well
    float iconWellSize = compact ? 26.f : 31.f;
    float iconX = compact ? 22.f : 26.f;
    float iconY = compact ? (height - 19.f) : (height / 2.f);

    auto iconWell = makeRoundedBox(
        iconWellSize,
        iconWellSize,
        m_entry.isEarned ? ccc3(22, 50, 36) : ccc3(20, 26, 42),
        235,
        0.25f
    );
    iconWell->setPosition({iconX, iconY});
    this->addChild(iconWell);

    // Clickable reward icon
    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    menu->setContentSize({width, height});
    this->addChild(menu);

    auto iconNode = buildRewardNode(m_entry, usePlayerColors);
    if (iconNode) {
        float targetScale = compact ? 0.50f : 0.60f;
        if (m_entry.isCoinOnly) {
            iconNode->setScale(targetScale);
            iconNode->setPosition({iconX, iconY});
            this->addChild(iconNode, 2);
        } else {
            auto btn = CCMenuItemSpriteExtra::create(
                iconNode,
                this,
                menu_selector(AchievementCard::onIconClicked)
            );
            btn->setPosition({iconX, iconY});
            btn->setScale(targetScale);
            btn->m_baseScale = targetScale;
            menu->addChild(btn);
        }
    }

    // Earned checkmark badge
    if (m_entry.isEarned) {
        auto check = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
        if (check) {
            check->setScale(compact ? 0.45f : 0.52f);
            check->setPosition({width - 9.f, height - 9.f});
            this->addChild(check, 3);
        }
    }

    bool hasProgress = showStatProgress && !m_entry.statKey.empty() && m_entry.targetValue > 0;
    std::string descStr = m_entry.isEarned ? m_entry.achievedDescription : m_entry.description;

    if (compact) {
        // Title beside icon
        float titleMaxW = width - (m_entry.isEarned ? 56.f : 44.f);
        auto titleLbl = CCLabelBMFont::create(m_entry.title.c_str(), m_entry.isEarned ? "goldFont.fnt" : "bigFont.fnt");
        titleLbl->setAnchorPoint({0.f, 0.5f});
        titleLbl->limitLabelWidth(titleMaxW, m_entry.isEarned ? 0.34f : 0.25f, 0.14f);
        titleLbl->setPosition({39.f, height - 18.f});
        this->addChild(titleLbl);

        // Description below icon
        auto descLbl = CCLabelBMFont::create(descStr.c_str(), "chatFont.fnt");
        descLbl->setAnchorPoint({0.f, 0.5f});
        descLbl->setColor(m_entry.isEarned ? ccc3(215, 248, 220) : ccc3(205, 215, 232));
        descLbl->limitLabelWidth(width - 16.f, 0.38f, 0.22f);
        descLbl->setPosition({9.f, hasProgress ? 17.f : 15.f});
        this->addChild(descLbl);

        if (hasProgress) {
            int clampedCur = std::min(m_entry.currentValue, m_entry.targetValue);
            float ratio = std::clamp(static_cast<float>(clampedCur) / static_cast<float>(m_entry.targetValue), 0.f, 1.f);

            std::string statStr = achdata::formatWithCommas(m_entry.currentValue) + "/" + achdata::formatWithCommas(m_entry.targetValue);
            auto statLbl = CCLabelBMFont::create(statStr.c_str(), "chatFont.fnt");
            statLbl->setScale(0.30f);
            statLbl->setAnchorPoint({1.f, 0.5f});
            statLbl->setColor(m_entry.isEarned ? ccc3(145, 245, 165) : ccc3(180, 210, 255));
            statLbl->setPosition({width - 8.f, 7.f});
            this->addChild(statLbl);

            float barW = std::max(30.f, width - 16.f - statLbl->getScaledContentWidth() - 6.f);
            float barH = 3.5f;

            auto barBg = makeRect(barW, barH, {16, 22, 34}, 255);
            barBg->setPosition({9.f, 7.f});
            this->addChild(barBg);

            if (ratio > 0.f) {
                ccColor3B fillCol = m_entry.isEarned ? ccc3(110, 235, 130) : ccc3(95, 190, 255);
                if (!m_entry.isEarned && usePlayerColors) {
                    if (auto gm = GameManager::sharedState()) {
                        fillCol = gm->colorForIdx(gm->getPlayerColor());
                    }
                }
                auto barFill = makeRect(std::max(2.f, barW * ratio), barH, fillCol, 255);
                barFill->setPosition({9.f, 7.f});
                this->addChild(barFill);
            }
        }
    } else {
        // Wide single-column row (310 x 41)
        float textLeft = 48.f;
        float rightPad = m_entry.isEarned ? 22.f : 10.f;
        float maxTextW = width - textLeft - rightPad;

        // Category pill (only when viewing "All")
        float pillSpace = 0.f;
        if (showCategoryTag) {
            const auto& meta = achdata::getCategoryMeta(m_entry.category);
            auto tagLbl = CCLabelBMFont::create(meta.shortName.c_str(), "chatFont.fnt");
            tagLbl->setScale(0.32f);
            tagLbl->setColor({175, 205, 245});
            float tagW = tagLbl->getScaledContentWidth() + 8.f;
            float tagH = 10.5f;
            float tagRight = m_entry.isEarned ? (width - 20.f) : (width - 7.f);
            auto tagBg = makeRect(tagW, tagH, {18, 26, 44}, 220);
            tagBg->setPosition({tagRight - tagW, height - 11.5f});
            this->addChild(tagBg);
            tagLbl->setPosition({tagRight - tagW / 2.f, height - 11.5f});
            this->addChild(tagLbl, 2);
            pillSpace = tagW + 6.f;
        }

        // Title
        auto titleLbl = CCLabelBMFont::create(m_entry.title.c_str(), m_entry.isEarned ? "goldFont.fnt" : "bigFont.fnt");
        titleLbl->setAnchorPoint({0.f, 0.5f});
        titleLbl->limitLabelWidth(maxTextW - pillSpace, m_entry.isEarned ? 0.38f : 0.29f, 0.16f);
        titleLbl->setPosition({textLeft, height - 11.5f});
        this->addChild(titleLbl);

        // Description (single clean line, auto-scaled to fit width)
        auto descLbl = CCLabelBMFont::create(descStr.c_str(), "chatFont.fnt");
        descLbl->setAnchorPoint({0.f, 0.5f});
        descLbl->setColor(m_entry.isEarned ? ccc3(215, 248, 220) : ccc3(205, 215, 232));
        descLbl->limitLabelWidth(maxTextW, 0.42f, 0.22f);
        descLbl->setPosition({textLeft, hasProgress ? (height - 23.5f) : (height / 2.f - 5.5f)});
        this->addChild(descLbl);

        // Pixel-exact stat progress bar + counter
        if (hasProgress) {
            int clampedCur = std::min(m_entry.currentValue, m_entry.targetValue);
            float ratio = std::clamp(static_cast<float>(clampedCur) / static_cast<float>(m_entry.targetValue), 0.f, 1.f);

            std::string statStr = achdata::formatWithCommas(m_entry.currentValue) + " / " + achdata::formatWithCommas(m_entry.targetValue);
            auto statLbl = CCLabelBMFont::create(statStr.c_str(), "chatFont.fnt");
            statLbl->setScale(0.34f);
            statLbl->setAnchorPoint({1.f, 0.5f});
            statLbl->setColor(m_entry.isEarned ? ccc3(145, 245, 165) : ccc3(185, 215, 255));
            statLbl->setPosition({width - 8.f, 7.5f});
            this->addChild(statLbl);

            float barW = std::max(50.f, width - textLeft - statLbl->getScaledContentWidth() - 16.f);
            float barH = 4.f;

            auto barBg = makeRect(barW, barH, {16, 22, 34}, 255);
            barBg->setPosition({textLeft, 7.5f});
            this->addChild(barBg);

            if (ratio > 0.f) {
                ccColor3B fillCol = m_entry.isEarned ? ccc3(110, 235, 130) : ccc3(95, 190, 255);
                if (!m_entry.isEarned && usePlayerColors) {
                    if (auto gm = GameManager::sharedState()) {
                        fillCol = gm->colorForIdx(gm->getPlayerColor());
                    }
                }
                auto barFill = makeRect(std::max(3.f, barW * ratio), barH, fillCol, 255);
                barFill->setPosition({textLeft, 7.5f});
                this->addChild(barFill);
            }
        }
    }

    return true;
}

void AchievementCard::onIconClicked(CCObject* sender) {
    if (m_entry.isCoinOnly || m_entry.rewardID <= 0) return;
    if (auto popup = ItemInfoPopup::create(m_entry.rewardID, m_entry.unlockType)) {
        popup->show();
    }
}
