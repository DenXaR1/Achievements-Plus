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
    ccColor3B cardBgCol     = m_entry.isEarned ? ccc3(52, 130, 46)  : ccc3(138, 80, 36);
    ccColor3B cardBorderCol = m_entry.isEarned ? ccc3(24, 62, 20)   : ccc3(56, 30, 12);
    ccColor3B stripCol      = m_entry.isEarned ? ccc3(145, 248, 78) : ccc3(238, 184, 78);
    ccColor3B wellBgCol     = m_entry.isEarned ? ccc3(30, 76, 26)   : ccc3(78, 42, 18);
    ccColor3B wellBorderCol = m_entry.isEarned ? ccc3(18, 46, 15)   : ccc3(42, 22, 9);
    ccColor3B descCol       = m_entry.isEarned ? ccc3(230, 255, 214): ccc3(250, 234, 204);
    ccColor3B statCol       = m_entry.isEarned ? ccc3(180, 255, 132): ccc3(255, 222, 142);
    ccColor3B barTroughCol  = m_entry.isEarned ? ccc3(22, 54, 18)   : ccc3(48, 25, 11);
    ccColor3B barOutlineCol = m_entry.isEarned ? ccc3(12, 32, 10)   : ccc3(28, 14, 6);
    ccColor3B defaultFill   = m_entry.isEarned ? ccc3(130, 242, 68) : ccc3(255, 202, 56);
    ccColor3B tagBgCol      = m_entry.isEarned ? ccc3(30, 76, 26)   : ccc3(78, 42, 18);
    ccColor3B tagBorderCol  = m_entry.isEarned ? ccc3(16, 44, 14)   : ccc3(40, 20, 8);
    ccColor3B tagTextCol    = m_entry.isEarned ? ccc3(208, 255, 182): ccc3(252, 226, 172);

    // Generously rounded vanilla GD card with dark outer rim
    auto bg = uihelp::makeFramedBox(
        width,
        height,
        cardBgCol,
        cardBorderCol,
        m_entry.isEarned ? 248 : 245,
        220,
        0.54f,
        1.3f
    );
    bg->setPosition({width / 2.f, height / 2.f});
    this->addChild(bg);

    // Rounded vertical pill accent strip
    auto strip = uihelp::makeVerticalPill(3.5f, height - 14.f, stripCol, 250);
    strip->setPosition({5.5f, height / 2.f});
    this->addChild(strip);

    // Rounded icon well with dark rim
    float iconWellSize = compact ? 25.f : 31.f;
    float iconX = compact ? 22.f : 27.f;
    float iconY = compact ? (height - 17.5f) : (height / 2.f);

    auto iconWell = uihelp::makeFramedBox(
        iconWellSize,
        iconWellSize,
        wellBgCol,
        wellBorderCol,
        240,
        215,
        0.44f,
        1.0f
    );
    iconWell->setPosition({iconX, iconY});
    this->addChild(iconWell);

    // Clickable reward icon (clipped to ScrollLayer viewport)
    CCMenu* menu = clipNode ? static_cast<CCMenu*>(uihelp::ClippedMenu::create(clipNode)) : CCMenu::create();
    menu->setPosition({0.f, 0.f});
    menu->setContentSize({width, height});
    this->addChild(menu);

    auto iconNode = buildRewardNode(m_entry, usePlayerColors);
    if (iconNode) {
        float targetScale = compact ? 0.46f : 0.60f;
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
            check->setScale(compact ? 0.42f : 0.50f);
            check->setPosition({width - 10.f, height - 10.f});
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
        titleLbl->limitLabelWidth(titleMaxW, m_entry.isEarned ? 0.33f : 0.24f, 0.14f);
        titleLbl->setPosition({38.f, height - 17.5f});
        this->addChild(titleLbl);

        // Description below icon
        auto descLbl = CCLabelBMFont::create(descStr.c_str(), "chatFont.fnt");
        descLbl->setAnchorPoint({0.f, 0.5f});
        descLbl->setColor(descCol);
        descLbl->limitLabelWidth(width - 18.f, 0.36f, 0.22f);
        descLbl->setPosition({10.f, hasProgress ? 18.f : 14.f});
        this->addChild(descLbl);

        if (hasProgress) {
            int clampedCur = std::min(m_entry.currentValue, m_entry.targetValue);
            float ratio = std::clamp(static_cast<float>(clampedCur) / static_cast<float>(m_entry.targetValue), 0.f, 1.f);

            std::string statStr = achdata::formatWithCommas(m_entry.currentValue) + "/" + achdata::formatWithCommas(m_entry.targetValue);
            auto statLbl = CCLabelBMFont::create(statStr.c_str(), "chatFont.fnt");
            statLbl->setScale(0.28f);
            statLbl->setAnchorPoint({1.f, 0.5f});
            statLbl->setColor(statCol);
            statLbl->setPosition({width - 9.f, 8.5f});
            this->addChild(statLbl);

            float barW = std::max(28.f, width - 19.f - statLbl->getScaledContentWidth() - 6.f);
            auto bar = uihelp::makePillProgressBar(barW, 5.5f, ratio, barTroughCol, fillCol, barOutlineCol);
            bar->setPosition({10.f, 8.5f});
            this->addChild(bar);
        }
    } else {
        // Wide single-column row (~288 x 44)
        float textLeft = 50.f;
        float rightPad = m_entry.isEarned ? 22.f : 11.f;
        float maxTextW = width - textLeft - rightPad;

        // Rounded capsule category pill (only when viewing "All")
        float pillSpace = 0.f;
        if (showCategoryTag) {
            const auto& meta = achdata::getCategoryMeta(m_entry.category);
            auto tagLbl = CCLabelBMFont::create(meta.shortName.c_str(), "chatFont.fnt");
            tagLbl->setScale(0.31f);
            tagLbl->setColor(tagTextCol);
            float tagW = std::max(26.f, tagLbl->getScaledContentWidth() + 10.f);
            float tagH = 10.5f;
            float tagRight = m_entry.isEarned ? (width - 20.f) : (width - 8.f);

            auto tagBorder = uihelp::makeCapsule(tagW + 1.6f, tagH + 1.6f, tagBorderCol, 200);
            tagBorder->setPosition({tagRight - tagW - 0.8f, height - 12.f});
            this->addChild(tagBorder);

            auto tagBg = uihelp::makeCapsule(tagW, tagH, tagBgCol, 245);
            tagBg->setPosition({tagRight - tagW, height - 12.f});
            this->addChild(tagBg);

            tagLbl->setPosition({tagRight - tagW / 2.f, height - 12.f});
            this->addChild(tagLbl, 2);
            pillSpace = tagW + 6.f;
        }

        // Title
        auto titleLbl = CCLabelBMFont::create(m_entry.title.c_str(), m_entry.isEarned ? "goldFont.fnt" : "bigFont.fnt");
        titleLbl->setAnchorPoint({0.f, 0.5f});
        titleLbl->limitLabelWidth(maxTextW - pillSpace, m_entry.isEarned ? 0.38f : 0.29f, 0.16f);
        titleLbl->setPosition({textLeft, height - 12.f});
        this->addChild(titleLbl);

        // Description (single clean line, auto-scaled to fit width)
        auto descLbl = CCLabelBMFont::create(descStr.c_str(), "chatFont.fnt");
        descLbl->setAnchorPoint({0.f, 0.5f});
        descLbl->setColor(descCol);
        descLbl->limitLabelWidth(maxTextW, 0.41f, 0.22f);
        descLbl->setPosition({textLeft, hasProgress ? (height - 25.f) : (height / 2.f - 5.5f)});
        this->addChild(descLbl);

        // Vanilla rounded pill progress bar + counter
        if (hasProgress) {
            int clampedCur = std::min(m_entry.currentValue, m_entry.targetValue);
            float ratio = std::clamp(static_cast<float>(clampedCur) / static_cast<float>(m_entry.targetValue), 0.f, 1.f);

            std::string statStr = achdata::formatWithCommas(m_entry.currentValue) + " / " + achdata::formatWithCommas(m_entry.targetValue);
            auto statLbl = CCLabelBMFont::create(statStr.c_str(), "chatFont.fnt");
            statLbl->setScale(0.34f);
            statLbl->setAnchorPoint({1.f, 0.5f});
            statLbl->setColor(statCol);
            statLbl->setPosition({width - 9.f, 9.f});
            this->addChild(statLbl);

            float barW = std::max(46.f, width - textLeft - statLbl->getScaledContentWidth() - 18.f);
            auto bar = uihelp::makePillProgressBar(barW, 6.2f, ratio, barTroughCol, fillCol, barOutlineCol);
            bar->setPosition({textLeft, 9.f});
            this->addChild(bar);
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
