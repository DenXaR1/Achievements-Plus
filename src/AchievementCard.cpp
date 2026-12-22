#include "AchievementCard.hpp"

#include <algorithm>

using namespace geode::prelude;

namespace {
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
                        lock->setScale(0.65f);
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
                    lock->setScale(0.65f);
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

    // Card background
    auto bg = CCScale9Sprite::create("square02b_001.png");
    bg->setContentSize({width, height});
    bg->setPosition({width / 2.f, height / 2.f});
    if (m_entry.isEarned) {
        bg->setColor({36, 78, 56});
        bg->setOpacity(235);
    } else {
        bg->setColor({32, 42, 66});
        bg->setOpacity(225);
    }
    this->addChild(bg);

    // Subtle left status strip
    auto strip = CCScale9Sprite::create("square02b_001.png");
    strip->setContentSize({3.5f, height - 10.f});
    strip->setPosition({4.5f, height / 2.f});
    strip->setColor(m_entry.isEarned ? ccc3(110, 235, 130) : ccc3(95, 130, 190));
    strip->setOpacity(230);
    this->addChild(strip);

    // Icon well
    float iconWellSize = compact ? 30.f : 38.f;
    float iconX = compact ? 24.f : 30.f;
    float iconY = compact ? (height - 22.f) : (height / 2.f);

    auto iconWell = CCScale9Sprite::create("square02b_001.png");
    iconWell->setContentSize({iconWellSize, iconWellSize});
    iconWell->setPosition({iconX, iconY});
    iconWell->setColor(m_entry.isEarned ? ccc3(24, 52, 38) : ccc3(22, 28, 44));
    iconWell->setOpacity(220);
    this->addChild(iconWell);

    // Clickable reward icon
    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    menu->setContentSize({width, height});
    this->addChild(menu);

    auto iconNode = buildRewardNode(m_entry, usePlayerColors);
    if (iconNode) {
        float targetScale = compact ? 0.56f : 0.68f;
        if (m_entry.isCoinOnly) {
            targetScale = compact ? 0.55f : 0.68f;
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
            check->setScale(compact ? 0.52f : 0.62f);
            check->setPosition({width - 11.f, height - 11.f});
            this->addChild(check, 3);
        }
    }

    bool hasProgress = showStatProgress && !m_entry.statKey.empty() && m_entry.targetValue > 0;
    std::string descStr = m_entry.isEarned ? m_entry.achievedDescription : m_entry.description;

    if (compact) {
        // Title beside icon
        float titleMaxW = width - 58.f;
        auto titleLbl = CCLabelBMFont::create(m_entry.title.c_str(), m_entry.isEarned ? "goldFont.fnt" : "bigFont.fnt");
        titleLbl->setAnchorPoint({0.f, 0.5f});
        titleLbl->limitLabelWidth(titleMaxW, m_entry.isEarned ? 0.36f : 0.28f, 0.16f);
        titleLbl->setPosition({44.f, height - 21.f});
        this->addChild(titleLbl);

        // Description below icon
        auto descArea = SimpleTextArea::create(descStr, "chatFont.fnt", 0.42f, width - 18.f);
        descArea->setAlignment(kCCTextAlignmentLeft);
        descArea->setWrappingMode(WrappingMode::SPACE_WRAP);
        descArea->setAnchorPoint({0.f, 1.f});
        descArea->setColor(m_entry.isEarned ? ccc3(215, 248, 220) : ccc3(205, 215, 232));
        descArea->setPosition({10.f, height - 38.f});
        this->addChild(descArea);

        if (hasProgress) {
            float barW = width - 20.f;
            float barH = 4.5f;
            float ratio = std::clamp(static_cast<float>(m_entry.currentValue) / static_cast<float>(m_entry.targetValue), 0.f, 1.f);

            auto barBg = CCScale9Sprite::create("square02b_001.png");
            barBg->setContentSize({barW, barH});
            barBg->setAnchorPoint({0.f, 0.5f});
            barBg->setPosition({10.f, 9.f});
            barBg->setColor({18, 24, 38});
            this->addChild(barBg);

            if (ratio > 0.f) {
                auto barFill = CCScale9Sprite::create("square02b_001.png");
                barFill->setContentSize({std::max(3.f, barW * ratio), barH});
                barFill->setAnchorPoint({0.f, 0.5f});
                barFill->setPosition({10.f, 9.f});
                barFill->setColor(m_entry.isEarned ? ccc3(110, 235, 130) : ccc3(95, 185, 255));
                this->addChild(barFill);
            }
        }
    } else {
        // Wide single-column layout
        float textLeft = 56.f;
        float rightPad = m_entry.isEarned ? 24.f : 12.f;
        float maxTextW = width - textLeft - rightPad;

        // Title
        auto titleLbl = CCLabelBMFont::create(m_entry.title.c_str(), m_entry.isEarned ? "goldFont.fnt" : "bigFont.fnt");
        titleLbl->setAnchorPoint({0.f, 0.5f});
        titleLbl->limitLabelWidth(maxTextW - (showCategoryTag ? 62.f : 0.f), m_entry.isEarned ? 0.42f : 0.33f, 0.2f);
        titleLbl->setPosition({textLeft, height - 13.f});
        this->addChild(titleLbl);

        // Optional category pill in top-right (when viewing "All")
        if (showCategoryTag) {
            const auto& meta = achdata::getCategoryMeta(m_entry.category);
            auto tagBg = CCScale9Sprite::create("square02b_001.png");
            tagBg->setColor({20, 28, 46});
            tagBg->setOpacity(200);
            auto tagLbl = CCLabelBMFont::create(meta.shortName.c_str(), "chatFont.fnt");
            tagLbl->setScale(0.38f);
            tagLbl->setColor({165, 195, 240});
            float tagW = tagLbl->getScaledContentWidth() + 10.f;
            float tagH = 11.f;
            tagBg->setContentSize({tagW, tagH});
            float tagRight = m_entry.isEarned ? (width - 22.f) : (width - 8.f);
            tagBg->setPosition({tagRight - tagW / 2.f, height - 13.f});
            tagLbl->setPosition({tagRight - tagW / 2.f, height - 13.f});
            this->addChild(tagBg);
            this->addChild(tagLbl, 2);
        }

        // Description
        auto descArea = SimpleTextArea::create(descStr, "chatFont.fnt", 0.46f, maxTextW);
        descArea->setAlignment(kCCTextAlignmentLeft);
        descArea->setWrappingMode(WrappingMode::SPACE_WRAP);
        descArea->setAnchorPoint({0.f, 1.f});
        descArea->setColor(m_entry.isEarned ? ccc3(215, 248, 220) : ccc3(205, 215, 232));
        descArea->setPosition({textLeft, height - 22.f});
        this->addChild(descArea);

        // Stat progress bar + counter
        if (hasProgress) {
            int clampedCur = std::min(m_entry.currentValue, m_entry.targetValue);
            float ratio = std::clamp(static_cast<float>(clampedCur) / static_cast<float>(m_entry.targetValue), 0.f, 1.f);

            std::string statStr = achdata::formatWithCommas(m_entry.currentValue) + " / " + achdata::formatWithCommas(m_entry.targetValue);
            auto statLbl = CCLabelBMFont::create(statStr.c_str(), "chatFont.fnt");
            statLbl->setScale(0.38f);
            statLbl->setAnchorPoint({1.f, 0.5f});
            statLbl->setColor(m_entry.isEarned ? ccc3(145, 245, 165) : ccc3(180, 210, 255));
            statLbl->setPosition({width - 10.f, 9.f});
            this->addChild(statLbl);

            float barW = std::max(60.f, width - textLeft - statLbl->getScaledContentWidth() - 18.f);
            float barH = 5.f;

            auto barBg = CCScale9Sprite::create("square02b_001.png");
            barBg->setContentSize({barW, barH});
            barBg->setAnchorPoint({0.f, 0.5f});
            barBg->setPosition({textLeft, 9.f});
            barBg->setColor({18, 24, 38});
            this->addChild(barBg);

            if (ratio > 0.f) {
                ccColor3B fillCol = m_entry.isEarned ? ccc3(110, 235, 130) : ccc3(95, 185, 255);
                if (!m_entry.isEarned && usePlayerColors) {
                    if (auto gm = GameManager::sharedState()) {
                        fillCol = gm->colorForIdx(gm->getPlayerColor());
                    }
                }
                auto barFill = CCScale9Sprite::create("square02b_001.png");
                barFill->setContentSize({std::max(4.f, barW * ratio), barH});
                barFill->setAnchorPoint({0.f, 0.5f});
                barFill->setPosition({textLeft, 9.f});
                barFill->setColor(fillCol);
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
