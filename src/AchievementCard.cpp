#include "AchievementCard.hpp"
#include "UIHelpers.hpp"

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
                    coin->setColor({160, 145, 125});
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
    bool usePlayerColors,
    CCNode* clipNode
) {
    auto ret = new AchievementCard();
    if (ret && ret->init(entry, width, height, compact, showCategoryTag, showStatProgress, usePlayerColors, clipNode)) {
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
    bool usePlayerColors,
    CCNode* clipNode
) {
    if (!CCNode::init()) return false;

    m_entry = entry;
    this->setContentSize({width, height});
    this->setAnchorPoint({0.f, 0.f});

    // Vanilla GD palette: lush green for earned cards, warm wood brown for locked cards
    ccColor3B cardBgCol   = m_entry.isEarned ? ccc3(52, 126, 46)  : ccc3(134, 76, 34);
    ccColor3B stripCol    = m_entry.isEarned ? ccc3(142, 245, 76) : ccc3(228, 174, 78);
    ccColor3B wellBgCol   = m_entry.isEarned ? ccc3(30, 76, 26)   : ccc3(80, 44, 18);
    ccColor3B descCol     = m_entry.isEarned ? ccc3(228, 255, 212): ccc3(248, 232, 200);
    ccColor3B statCol     = m_entry.isEarned ? ccc3(178, 255, 130): ccc3(255, 218, 138);
    ccColor3B barTroughCol= m_entry.isEarned ? ccc3(26, 62, 22)   : ccc3(54, 28, 12);
    ccColor3B defaultFill = m_entry.isEarned ? ccc3(130, 240, 68) : ccc3(255, 198, 52);
    ccColor3B tagBgCol    = m_entry.isEarned ? ccc3(30, 76, 26)   : ccc3(78, 42, 18);
    ccColor3B tagTextCol  = m_entry.isEarned ? ccc3(205, 255, 180): ccc3(252, 224, 168);

    // Rounded card background (scaled down so 9-slice never overflows)
    auto bg = uihelp::makeRoundedBox(
        width,
        height,
        cardBgCol,
        m_entry.isEarned ? 245 : 242,
        0.35f
    );
    bg->setPosition({width / 2.f, height / 2.f});
    this->addChild(bg);

    // Pixel-exact left status accent strip
    auto strip = uihelp::makeRect(3.f, height - 10.f, stripCol, 250);
    strip->setPosition({3.f, height / 2.f});
    this->addChild(strip);

    // Icon well
    float iconWellSize = compact ? 25.f : 32.f;
    float iconX = compact ? 21.f : 26.f;
    float iconY = compact ? (height - 17.5f) : (height / 2.f);

    auto iconWell = uihelp::makeRoundedBox(iconWellSize, iconWellSize, wellBgCol, 238, 0.25f);
    iconWell->setPosition({iconX, iconY});
    this->addChild(iconWell);

    // Clickable reward icon (clipped to ScrollLayer viewport)
    CCMenu* menu = clipNode ? static_cast<CCMenu*>(uihelp::ClippedMenu::create(clipNode)) : CCMenu::create();
    menu->setPosition({0.f, 0.f});
    menu->setContentSize({width, height});
    this->addChild(menu);

    auto iconNode = buildRewardNode(m_entry, usePlayerColors);
    if (iconNode) {
        float targetScale = compact ? 0.48f : 0.62f;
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
            check->setScale(compact ? 0.44f : 0.52f);
            check->setPosition({width - 9.5f, height - 9.5f});
            this->addChild(check, 3);
        }
    }

    bool hasProgress = showStatProgress && !m_entry.statKey.empty() && m_entry.targetValue > 0;
    std::string descStr = m_entry.isEarned ? m_entry.achievedDescription : m_entry.description;

    ccColor3B fillCol = defaultFill;
    if (!m_entry.isEarned && usePlayerColors) {
        if (auto gm = GameManager::sharedState()) {
            fillCol = gm->colorForIdx(gm->getPlayerColor());
        }
    }

    if (compact) {
        // Title beside icon
        float titleMaxW = width - (m_entry.isEarned ? 54.f : 42.f);
        auto titleLbl = CCLabelBMFont::create(m_entry.title.c_str(), m_entry.isEarned ? "goldFont.fnt" : "bigFont.fnt");
        titleLbl->setAnchorPoint({0.f, 0.5f});
        titleLbl->limitLabelWidth(titleMaxW, m_entry.isEarned ? 0.34f : 0.25f, 0.14f);
        titleLbl->setPosition({37.f, height - 17.5f});
        this->addChild(titleLbl);

        // Description below icon
        auto descLbl = CCLabelBMFont::create(descStr.c_str(), "chatFont.fnt");
        descLbl->setAnchorPoint({0.f, 0.5f});
        descLbl->setColor(descCol);
        descLbl->limitLabelWidth(width - 16.f, 0.38f, 0.22f);
        descLbl->setPosition({9.f, hasProgress ? 17.f : 13.f});
        this->addChild(descLbl);

        if (hasProgress) {
            int clampedCur = std::min(m_entry.currentValue, m_entry.targetValue);
            float ratio = std::clamp(static_cast<float>(clampedCur) / static_cast<float>(m_entry.targetValue), 0.f, 1.f);

            std::string statStr = achdata::formatWithCommas(m_entry.currentValue) + "/" + achdata::formatWithCommas(m_entry.targetValue);
            auto statLbl = CCLabelBMFont::create(statStr.c_str(), "chatFont.fnt");
            statLbl->setScale(0.30f);
            statLbl->setAnchorPoint({1.f, 0.5f});
            statLbl->setColor(statCol);
            statLbl->setPosition({width - 8.f, 7.f});
            this->addChild(statLbl);

            float barW = std::max(30.f, width - 16.f - statLbl->getScaledContentWidth() - 6.f);
            float barH = 4.f;

            auto barBg = uihelp::makeRect(barW, barH, barTroughCol, 255);
            barBg->setPosition({9.f, 7.f});
            this->addChild(barBg);

            if (ratio > 0.f) {
                auto barFill = uihelp::makeRect(std::max(2.f, barW * ratio), barH, fillCol, 255);
                barFill->setPosition({9.f, 7.f});
                this->addChild(barFill);
            }
        }
    } else {
        // Wide single-column row (~302 x 43)
        float textLeft = 49.f;
        float rightPad = m_entry.isEarned ? 22.f : 10.f;
        float maxTextW = width - textLeft - rightPad;

        // Category pill (only when viewing "All")
        float pillSpace = 0.f;
        if (showCategoryTag) {
            const auto& meta = achdata::getCategoryMeta(m_entry.category);
            auto tagLbl = CCLabelBMFont::create(meta.shortName.c_str(), "chatFont.fnt");
            tagLbl->setScale(0.32f);
            tagLbl->setColor(tagTextCol);
            float tagW = tagLbl->getScaledContentWidth() + 8.f;
            float tagH = 10.5f;
            float tagRight = m_entry.isEarned ? (width - 20.f) : (width - 7.f);
            auto tagBg = uihelp::makeRect(tagW, tagH, tagBgCol, 230);
            tagBg->setPosition({tagRight - tagW, height - 11.5f});
            this->addChild(tagBg);
            tagLbl->setPosition({tagRight - tagW / 2.f, height - 11.5f});
            this->addChild(tagLbl, 2);
            pillSpace = tagW + 6.f;
        }

        // Title
        auto titleLbl = CCLabelBMFont::create(m_entry.title.c_str(), m_entry.isEarned ? "goldFont.fnt" : "bigFont.fnt");
        titleLbl->setAnchorPoint({0.f, 0.5f});
        titleLbl->limitLabelWidth(maxTextW - pillSpace, m_entry.isEarned ? 0.40f : 0.30f, 0.16f);
        titleLbl->setPosition({textLeft, height - 11.5f});
        this->addChild(titleLbl);

        // Description (single clean line, auto-scaled to fit width)
        auto descLbl = CCLabelBMFont::create(descStr.c_str(), "chatFont.fnt");
        descLbl->setAnchorPoint({0.f, 0.5f});
        descLbl->setColor(descCol);
        descLbl->limitLabelWidth(maxTextW, 0.43f, 0.22f);
        descLbl->setPosition({textLeft, hasProgress ? (height - 24.5f) : (height / 2.f - 5.5f)});
        this->addChild(descLbl);

        // Pixel-exact stat progress bar + counter
        if (hasProgress) {
            int clampedCur = std::min(m_entry.currentValue, m_entry.targetValue);
            float ratio = std::clamp(static_cast<float>(clampedCur) / static_cast<float>(m_entry.targetValue), 0.f, 1.f);

            std::string statStr = achdata::formatWithCommas(m_entry.currentValue) + " / " + achdata::formatWithCommas(m_entry.targetValue);
            auto statLbl = CCLabelBMFont::create(statStr.c_str(), "chatFont.fnt");
            statLbl->setScale(0.35f);
            statLbl->setAnchorPoint({1.f, 0.5f});
            statLbl->setColor(statCol);
            statLbl->setPosition({width - 8.f, 8.f});
            this->addChild(statLbl);

            float barW = std::max(50.f, width - textLeft - statLbl->getScaledContentWidth() - 16.f);
            float barH = 4.5f;

            auto barBg = uihelp::makeRect(barW, barH, barTroughCol, 255);
            barBg->setPosition({textLeft, 8.f});
            this->addChild(barBg);

            if (ratio > 0.f) {
                auto barFill = uihelp::makeRect(std::max(3.f, barW * ratio), barH, fillCol, 255);
                barFill->setPosition({textLeft, 8.f});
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
