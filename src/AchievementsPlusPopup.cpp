#include "AchievementsPlusPopup.hpp"
#include "AchievementCard.hpp"
#include "UIHelpers.hpp"

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace {
    constexpr float kPopupW = 470.f;
    constexpr float kPopupH = 285.f;

    constexpr float kSidebarX = 12.f;
    constexpr float kSidebarY = 12.f;
    constexpr float kSidebarW = 122.f;
    constexpr float kSidebarH = 226.f;
    constexpr float kSbScrollW = kSidebarW - 10.f;
    constexpr float kSbScrollH = kSidebarH - 6.f;

    constexpr float kRightX = 142.f;
    constexpr float kRightW = 316.f;
    constexpr float kListY = 12.f;
    constexpr float kListH = 181.f;
    constexpr float kListScrollW = kRightW - 10.f;
    constexpr float kListScrollH = kListH - 6.f;

    // Cache the parsed JSON dataset across opens so opening/closing is instant
    std::vector<AchievementEntry>& getCachedAchievements(bool revealHints) {
        static std::vector<AchievementEntry> s_cache;
        static bool s_cachedHints = false;
        static bool s_loaded = false;

        if (!s_loaded || s_cachedHints != revealHints) {
            s_cache = achdata::loadAllAchievements(revealHints);
            s_cachedHints = revealHints;
            s_loaded = true;
        } else {
            achdata::refreshProgress(s_cache);
        }
        return s_cache;
    }
}

AchievementsPlusPopup* AchievementsPlusPopup::create() {
    auto ret = new AchievementsPlusPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool AchievementsPlusPopup::init() {
    if (!Popup::init(kPopupW, kPopupH)) return false;

    bool revealHints = Mod::get()->getSettingValue<bool>("show-secret-hints");
    m_allAchievements = getCachedAchievements(revealHints);

    this->setID("achievements-plus-popup");
    this->setZOrder(100);

    // Classic golden corner accents
    for (int i = 0; i < 4; ++i) {
        auto corner = CCSprite::createWithSpriteFrameName("dailyLevelCorner_001.png");
        if (!corner) break;
        bool right = (i == 1 || i == 3);
        bool top = (i == 2 || i == 3);
        corner->setAnchorPoint({right ? 1.f : 0.f, top ? 1.f : 0.f});
        corner->setPosition({right ? kPopupW : 0.f, top ? kPopupH : 0.f});
        corner->setFlipX(right);
        corner->setFlipY(top);
        corner->setScale(0.62f);
        m_mainLayer->addChild(corner, 5);
    }

    buildHeader();
    buildSidebar();
    buildContentArea();

    this->scheduleUpdate();
    return true;
}

void AchievementsPlusPopup::update(float dt) {
    Popup::update(dt);
    if (!m_cardsScroll || m_curTotalRows <= 0) return;

    float scrollFromTop = m_cardsScroll->getScrollFromTop();
    if (std::abs(scrollFromTop - m_lastScrollFromTop) > 0.5f) {
        m_lastScrollFromTop = scrollFromTop;
        updateVisibleCards(false);
    }
}

void AchievementsPlusPopup::buildHeader() {
    int total = static_cast<int>(m_allAchievements.size());
    int earned = 0;
    for (const auto& e : m_allAchievements) {
        if (e.isEarned) earned++;
    }
    float pct = total > 0 ? (100.f * static_cast<float>(earned) / static_cast<float>(total)) : 0.f;

    auto title = CCLabelBMFont::create("Achievements", "goldFont.fnt");
    title->setAnchorPoint({0.f, 0.5f});
    title->setScale(0.70f);
    title->setPosition({30.f, kPopupH - 22.f});
    m_mainLayer->addChild(title);

    // Overall progress text + pixel-exact bar
    bool usePlayerColors = Mod::get()->getSettingValue<bool>("use-player-colors");
    ccColor3B fillCol = {125, 240, 68};
    if (usePlayerColors) {
        if (auto gm = GameManager::sharedState()) {
            fillCol = gm->colorForIdx(gm->getPlayerColor());
        }
    }

    float barW = 148.f;
    float barH = 7.f;
    float barX = 198.f;
    float barY = kPopupH - 28.f;

    auto barBg = uihelp::makeRect(barW, barH, {54, 28, 12}, 255);
    barBg->setPosition({barX, barY});
    m_mainLayer->addChild(barBg);

    if (pct > 0.f) {
        auto barFill = uihelp::makeRect(std::max(4.f, barW * (pct / 100.f)), barH, fillCol, 255);
        barFill->setPosition({barX, barY});
        m_mainLayer->addChild(barFill);
    }

    std::string progText = fmt::format("{} / {}  ({:.1f}%)", earned, total, pct);
    auto progLbl = CCLabelBMFont::create(progText.c_str(), "bigFont.fnt");
    progLbl->setScale(0.27f);
    progLbl->setAnchorPoint({0.5f, 0.5f});
    progLbl->setPosition({barX + barW / 2.f, kPopupH - 16.f});
    m_mainLayer->addChild(progLbl);

    // Classic green "Vanilla" button on top right
    auto vanillaMenu = CCMenu::create();
    vanillaMenu->setPosition({0.f, 0.f});
    vanillaMenu->setContentSize({kPopupW, kPopupH});
    m_mainLayer->addChild(vanillaMenu);

    auto vanillaSpr = ButtonSprite::create("Vanilla", 50, true, "goldFont.fnt", "GJ_button_01.png", 20.f, 0.46f);
    auto vanillaBtn = CCMenuItemSpriteExtra::create(
        vanillaSpr,
        this,
        menu_selector(AchievementsPlusPopup::onOpenVanilla)
    );
    vanillaBtn->setPosition({kPopupW - 50.f, kPopupH - 22.f});
    vanillaMenu->addChild(vanillaBtn);

    // Subtle warm dark-brown divider under header
    auto divider = uihelp::makeRect(kPopupW - 24.f, 1.5f, {68, 36, 16}, 190);
    divider->setPosition({12.f, kPopupH - 40.f});
    m_mainLayer->addChild(divider);
}

void AchievementsPlusPopup::buildSidebar() {
    // Recessed dark-brown well matching native GD panels
    auto bg = uihelp::makeRoundedBox(kSidebarW, kSidebarH, {78, 42, 18}, 220, 0.5f);
    bg->setPosition({kSidebarX + kSidebarW / 2.f, kSidebarY + kSidebarH / 2.f});
    m_mainLayer->addChild(bg);

    // Vertically scrollable sidebar with rounded stencil clipping
    m_sidebarScroll = ScrollLayer::create({kSbScrollW, kSbScrollH}, true, true);
    m_sidebarScroll->setPosition({kSidebarX + 3.f + kSbScrollW / 2.f, kSidebarY + 3.f + kSbScrollH / 2.f});
    m_sidebarScroll->setStencil(uihelp::makeScrollStencil(kSbScrollW, kSbScrollH, 0.25f));
    m_sidebarScroll->setStealingTouches(true);
    m_sidebarScroll->setCancelTouchLimit(8.f);
    m_sidebarScroll->enableTouchClipping(true);
    m_sidebarScroll->enableScrollClipping(true);
    m_mainLayer->addChild(m_sidebarScroll, 1);

    m_sidebarMenu = uihelp::ClippedMenu::create(m_sidebarScroll);
    m_sidebarMenu->setPosition({0.f, 0.f});
    m_sidebarScroll->m_contentLayer->addChild(m_sidebarMenu);

    m_sidebarScrollbar = Scrollbar::create(m_sidebarScroll, Scrollbar::Style::GDScrollbar);
    m_sidebarScrollbar->setThumbColors(ccc4(245, 208, 118, 180), ccc4(255, 232, 158, 240));
    m_sidebarScrollbar->setPosition({kSidebarX + kSidebarW - 4.5f, kSidebarY + kSidebarH / 2.f});
    m_mainLayer->addChild(m_sidebarScrollbar, 2);

    rebuildSidebarButtons();
}

void AchievementsPlusPopup::rebuildSidebarButtons() {
    if (!m_sidebarScroll || !m_sidebarMenu) return;

    const auto& cats = achdata::getCategories();
    constexpr float itemH = 27.f;
    constexpr float gap = 3.f;
    constexpr float padY = 2.f;
    float btnW = kSbScrollW - 2.f;

    float totalH = padY * 2.f + static_cast<float>(cats.size()) * itemH + std::max(0, static_cast<int>(cats.size()) - 1) * gap;
    float contentH = std::max(kSbScrollH, totalH);

    m_sidebarMenu->removeAllChildren();
    m_sidebarMenu->setContentSize({kSbScrollW, contentH});
    m_sidebarScroll->m_contentLayer->setContentSize({kSbScrollW, contentH});

    for (size_t i = 0; i < cats.size(); ++i) {
        const auto& cat = cats[i];
        bool active = (cat.id == m_selectedCategory);

        int catTotal = 0;
        int catEarned = 0;
        for (const auto& e : m_allAchievements) {
            if (cat.id == AchievementCategory::All || e.category == cat.id) {
                catTotal++;
                if (e.isEarned) catEarned++;
            }
        }
        bool completed = (catTotal > 0 && catEarned == catTotal);
        float ratio = catTotal > 0 ? static_cast<float>(catEarned) / static_cast<float>(catTotal) : 0.f;

        auto node = CCNode::create();
        node->setContentSize({btnW, itemH});
        node->setAnchorPoint({0.5f, 0.5f});

        ccColor3B btnCol = ccc3(118, 66, 30);
        if (active) {
            btnCol = ccc3(184, 112, 34);
        } else if (completed) {
            btnCol = ccc3(62, 108, 46);
        }

        auto btnBg = uihelp::makeRoundedBox(btnW, itemH, btnCol, active ? 255 : 232, 0.25f);
        btnBg->setPosition({btnW / 2.f, itemH / 2.f});
        node->addChild(btnBg);

        if (active) {
            auto indicator = uihelp::makeRect(2.5f, itemH - 7.f, {255, 220, 72}, 255);
            indicator->setPosition({2.5f, itemH / 2.f});
            node->addChild(indicator);
        }

        // Category icon
        auto icon = CCSprite::createWithSpriteFrameName(cat.iconFrame.c_str());
        if (icon) {
            float maxSide = 15.f;
            float sc = std::min(maxSide / icon->getContentWidth(), maxSide / icon->getContentHeight());
            icon->setScale(sc);
            icon->setPosition({13.5f, itemH / 2.f + 1.5f});
            if (cat.useTint) icon->setColor(cat.tint);
            node->addChild(icon);
        }

        // Name
        auto nameLbl = CCLabelBMFont::create(cat.shortName.c_str(), active ? "goldFont.fnt" : "bigFont.fnt");
        nameLbl->setAnchorPoint({0.f, 0.5f});
        nameLbl->limitLabelWidth(btnW - 55.f, active ? 0.34f : 0.24f, 0.15f);
        nameLbl->setPosition({25.f, itemH / 2.f + 1.8f});
        node->addChild(nameLbl);

        // Count
        std::string cnt = fmt::format("{}/{}", catEarned, catTotal);
        auto cntLbl = CCLabelBMFont::create(cnt.c_str(), "chatFont.fnt");
        cntLbl->setAnchorPoint({1.f, 0.5f});
        cntLbl->setScale(0.32f);
        cntLbl->setColor(completed ? ccc3(165, 250, 110) : ccc3(250, 228, 185));
        cntLbl->setPosition({btnW - 4.5f, itemH / 2.f + 1.8f});
        node->addChild(cntLbl);

        // Progress bar along bottom edge
        float barW = btnW - 10.f;
        auto barBg = uihelp::makeRect(barW, 2.5f, {48, 25, 11}, 235);
        barBg->setPosition({5.f, 3.2f});
        node->addChild(barBg);

        if (ratio > 0.f) {
            ccColor3B fillCol = completed ? ccc3(130, 240, 68) : ccc3(255, 198, 52);
            auto barFill = uihelp::makeRect(std::max(2.f, barW * ratio), 2.5f, fillCol, 255);
            barFill->setPosition({5.f, 3.2f});
            node->addChild(barFill);
        }

        auto btn = CCMenuItemSpriteExtra::create(
            node,
            this,
            menu_selector(AchievementsPlusPopup::onCategorySelected)
        );
        btn->setTag(static_cast<int>(cat.id));
        btn->m_scaleMultiplier = 1.03f;
        float y = contentH - padY - (static_cast<float>(i) * (itemH + gap)) - itemH / 2.f;
        btn->setPosition({kSbScrollW / 2.f, y});
        m_sidebarMenu->addChild(btn);
    }

    m_sidebarScroll->scrollToFromTop(m_sidebarScrollOffset);
}

void AchievementsPlusPopup::buildContentArea() {
    // Search input (already uses GD's native dark brown box)
    m_searchInput = TextInput::create(172.f, "Search achievements...", "chatFont.fnt");
    m_searchInput->setScale(0.92f);
    m_searchInput->setPosition({kRightX + 80.f, 227.f});
    m_searchInput->setCallback([this](const std::string& text) {
        m_searchQuery = text;
        this->applyFilterAndResetScroll();
    });
    m_mainLayer->addChild(m_searchInput);

    // Filter pills menu
    m_filterMenu = CCMenu::create();
    m_filterMenu->setPosition({0.f, 0.f});
    m_filterMenu->setContentSize({kPopupW, kPopupH});
    m_mainLayer->addChild(m_filterMenu);
    rebuildFilterPills();

    // Section title & filtered result count row (y = 202.5)
    m_sectionInfoLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_sectionInfoLabel->setScale(0.45f);
    m_sectionInfoLabel->setAnchorPoint({0.f, 0.5f});
    m_sectionInfoLabel->setColor({255, 236, 198});
    m_sectionInfoLabel->setPosition({kRightX + 3.f, 202.5f});
    m_mainLayer->addChild(m_sectionInfoLabel);

    m_resultCountLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_resultCountLabel->setScale(0.40f);
    m_resultCountLabel->setAnchorPoint({1.f, 0.5f});
    m_resultCountLabel->setColor({240, 206, 142});
    m_resultCountLabel->setPosition({kRightX + kRightW - 4.f, 202.5f});
    m_mainLayer->addChild(m_resultCountLabel);

    // Recessed dark-brown cards well
    auto listBg = uihelp::makeRoundedBox(kRightW, kListH, {78, 42, 18}, 220, 0.5f);
    listBg->setPosition({kRightX + kRightW / 2.f, kListY + kListH / 2.f});
    m_mainLayer->addChild(listBg);

    // Virtualized vertical ScrollLayer with rounded stencil clipping
    m_cardsScroll = ScrollLayer::create({kListScrollW, kListScrollH}, true, true);
    m_cardsScroll->setPosition({kRightX + 3.f + kListScrollW / 2.f, kListY + 3.f + kListScrollH / 2.f});
    m_cardsScroll->setStencil(uihelp::makeScrollStencil(kListScrollW, kListScrollH, 0.28f));
    m_cardsScroll->setStealingTouches(true);
    m_cardsScroll->setCancelTouchLimit(8.f);
    m_cardsScroll->enableTouchClipping(true);
    m_cardsScroll->enableScrollClipping(true);
    m_mainLayer->addChild(m_cardsScroll, 1);

    m_cardsScrollbar = Scrollbar::create(m_cardsScroll, Scrollbar::Style::GDScrollbar);
    m_cardsScrollbar->setThumbColors(ccc4(245, 208, 118, 180), ccc4(255, 232, 158, 240));
    m_cardsScrollbar->setPosition({kRightX + kRightW - 4.5f, kListY + kListH / 2.f});
    m_mainLayer->addChild(m_cardsScrollbar, 2);

    applyFilterAndResetScroll();
}

void AchievementsPlusPopup::rebuildFilterPills() {
    if (!m_filterMenu) return;
    m_filterMenu->removeAllChildren();

    struct Pill {
        StatusFilter filter;
        const char* label;
    };
    static const Pill kPills[] = {
        {StatusFilter::All, "All"},
        {StatusFilter::Earned, "Done"},
        {StatusFilter::Locked, "Left"},
    };

    float pillW = 42.f;
    float pillH = 19.f;
    float gap = 4.f;
    float startX = kRightX + kRightW - (3 * pillW + 2 * gap) + pillW / 2.f;
    float y = 227.f;

    for (int i = 0; i < 3; ++i) {
        bool active = (m_statusFilter == kPills[i].filter);
        auto node = CCNode::create();
        node->setContentSize({pillW, pillH});
        node->setAnchorPoint({0.5f, 0.5f});

        ccColor3B bgCol = {92, 50, 22};
        if (active) {
            if (kPills[i].filter == StatusFilter::Earned) bgCol = ccc3(56, 148, 52);
            else if (kPills[i].filter == StatusFilter::Locked) bgCol = ccc3(166, 84, 34);
            else bgCol = ccc3(186, 116, 36);
        }
        auto bg = uihelp::makeRoundedBox(pillW, pillH, bgCol, active ? 255 : 225, 0.28f);
        bg->setPosition({pillW / 2.f, pillH / 2.f});
        node->addChild(bg);

        auto lbl = CCLabelBMFont::create(kPills[i].label, active ? "goldFont.fnt" : "bigFont.fnt");
        lbl->setScale(active ? 0.36f : 0.25f);
        lbl->setPosition({pillW / 2.f, pillH / 2.f});
        node->addChild(lbl);

        auto btn = CCMenuItemSpriteExtra::create(
            node,
            this,
            menu_selector(AchievementsPlusPopup::onFilterSelected)
        );
        btn->setTag(static_cast<int>(kPills[i].filter));
        btn->setPosition({startX + i * (pillW + gap), y});
        m_filterMenu->addChild(btn);
    }
}

void AchievementsPlusPopup::applyFilterAndResetScroll() {
    if (!m_cardsScroll) return;

    bool uncompletedFirst = Mod::get()->getSettingValue<bool>("uncompleted-first");
    m_curCompact = Mod::get()->getSettingValue<bool>("compact-grid");
    m_curShowStatProgress = Mod::get()->getSettingValue<bool>("show-stat-progress");
    m_curUsePlayerColors = Mod::get()->getSettingValue<bool>("use-player-colors");
    m_curShowCategoryTag = (m_selectedCategory == AchievementCategory::All);

    std::string q = achdata::toLowerASCII(m_searchQuery);

    m_filtered.clear();
    m_filtered.reserve(m_allAchievements.size());

    int catDone = 0;
    int catTotal = 0;

    for (const auto& e : m_allAchievements) {
        if (m_selectedCategory != AchievementCategory::All && e.category != m_selectedCategory) {
            continue;
        }
        catTotal++;
        if (e.isEarned) catDone++;

        if (m_statusFilter == StatusFilter::Earned && !e.isEarned) continue;
        if (m_statusFilter == StatusFilter::Locked && e.isEarned) continue;

        if (!q.empty()) {
            std::string hay = achdata::toLowerASCII(e.title + " " + e.description + " " + e.achievedDescription + " " + e.key);
            if (hay.find(q) == std::string::npos) continue;
        }
        m_filtered.push_back(&e);
    }

    if (uncompletedFirst) {
        std::stable_sort(m_filtered.begin(), m_filtered.end(), [](const AchievementEntry* a, const AchievementEntry* b) {
            return (!a->isEarned && b->isEarned);
        });
    }

    if (m_sectionInfoLabel) {
        const auto& meta = achdata::getCategoryMeta(m_selectedCategory);
        std::string info = fmt::format("{}  ({}/{})", meta.name, catDone, catTotal);
        m_sectionInfoLabel->setString(info.c_str());
    }

    if (m_resultCountLabel) {
        std::string countStr = (m_filtered.size() == 1)
            ? "1 shown"
            : fmt::format("{} shown", m_filtered.size());
        m_resultCountLabel->setString(countStr.c_str());
    }

    // Clear previously instantiated virtualized cards
    m_activeCards.clear();
    m_visibleStartIdx = -1;
    m_visibleEndIdx = -1;
    m_cardsScroll->m_contentLayer->removeAllChildren();

    // Compute layout metrics for the virtualized grid/list
    m_curCols = m_curCompact ? 2 : 1;
    m_curPadX = 2.f;
    m_curPadY = 3.f;
    m_curGapX = 4.f;
    m_curGapY = m_curCompact ? 4.f : 3.5f;
    m_curCardW = (kListScrollW - m_curPadX * 2.f - m_curGapX * (m_curCols - 1)) / static_cast<float>(m_curCols);
    m_curCardH = m_curCompact ? 52.f : 43.f;
    m_curTotalRows = (static_cast<int>(m_filtered.size()) + m_curCols - 1) / m_curCols;

    if (m_filtered.empty()) {
        m_curContentH = kListScrollH;
        m_cardsScroll->m_contentLayer->setContentSize({kListScrollW, kListScrollH});
        m_cardsScroll->scrollToTop();
        m_lastScrollFromTop = m_cardsScroll->getScrollFromTop();

        auto emptyLbl = CCLabelBMFont::create("No achievements match your filter.", "bigFont.fnt");
        emptyLbl->setScale(0.32f);
        emptyLbl->setColor({245, 222, 180});
        emptyLbl->setPosition({kListScrollW / 2.f, kListScrollH / 2.f});
        m_cardsScroll->m_contentLayer->addChild(emptyLbl);
        return;
    }

    float rawH = m_curPadY * 2.f + m_curTotalRows * m_curCardH + std::max(0, m_curTotalRows - 1) * m_curGapY;
    m_curContentH = std::max(kListScrollH, rawH);

    m_cardsScroll->m_contentLayer->setContentSize({kListScrollW, m_curContentH});
    m_cardsScroll->scrollToTop();
    m_lastScrollFromTop = m_cardsScroll->getScrollFromTop();

    updateVisibleCards(true);
}

void AchievementsPlusPopup::updateVisibleCards(bool force) {
    if (!m_cardsScroll || m_curTotalRows <= 0 || m_filtered.empty()) return;

    float scrollFromTop = m_cardsScroll->getScrollFromTop();
    float rowStride = m_curCardH + m_curGapY;

    // Visible window plus 1 buffer row above and 1 buffer row below
    int firstRow = std::max(0, static_cast<int>(std::floor((scrollFromTop - m_curPadY) / rowStride)) - 1);
    int lastRow = std::min(
        m_curTotalRows - 1,
        static_cast<int>(std::floor((scrollFromTop + kListScrollH - m_curPadY) / rowStride)) + 1
    );

    int firstIdx = firstRow * m_curCols;
    int endIdx = std::min(static_cast<int>(m_filtered.size()), (lastRow + 1) * m_curCols);

    if (!force && firstIdx == m_visibleStartIdx && endIdx == m_visibleEndIdx) {
        return;
    }

    // Remove cards that scrolled out of the active window
    for (auto it = m_activeCards.begin(); it != m_activeCards.end(); ) {
        if (it->first < firstIdx || it->first >= endIdx) {
            it->second->removeFromParent();
            it = m_activeCards.erase(it);
        } else {
            ++it;
        }
    }

    // Instantiate newly entered cards
    for (int i = firstIdx; i < endIdx; ++i) {
        if (m_activeCards.contains(i)) continue;

        auto card = AchievementCard::create(
            *m_filtered[i],
            m_curCardW,
            m_curCardH,
            m_curCompact,
            m_curShowCategoryTag,
            m_curShowStatProgress,
            m_curUsePlayerColors,
            m_cardsScroll
        );
        if (!card) continue;

        int r = i / m_curCols;
        int c = i % m_curCols;
        float x = m_curPadX + c * (m_curCardW + m_curGapX);
        float y = m_curContentH - m_curPadY - (r + 1) * m_curCardH - r * m_curGapY;
        card->setPosition({x, y});

        m_cardsScroll->m_contentLayer->addChild(card);
        m_activeCards.emplace(i, card);
    }

    m_visibleStartIdx = firstIdx;
    m_visibleEndIdx = endIdx;
}

void AchievementsPlusPopup::onCategorySelected(CCObject* sender) {
    auto cat = static_cast<AchievementCategory>(sender->getTag());
    if (m_selectedCategory == cat) return;
    if (m_sidebarScroll) {
        m_sidebarScrollOffset = m_sidebarScroll->getScrollFromTop();
    }
    m_selectedCategory = cat;
    rebuildSidebarButtons();
    applyFilterAndResetScroll();
}

void AchievementsPlusPopup::onFilterSelected(CCObject* sender) {
    auto filter = static_cast<StatusFilter>(sender->getTag());
    if (m_statusFilter == filter) return;
    m_statusFilter = filter;
    rebuildFilterPills();
    applyFilterAndResetScroll();
}

void AchievementsPlusPopup::onOpenVanilla(CCObject* sender) {
    if (auto page = AchievementsLayer::create()) {
        page->showLayer(false);
    }
}
