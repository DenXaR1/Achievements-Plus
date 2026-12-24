#include "AchievementsPlusPopup.hpp"
#include "AchievementCard.hpp"
#include "UIHelpers.hpp"

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace {
    constexpr float kMargin = 8.f;
    constexpr float kHeaderH = 40.f; // the single row above both lists
    constexpr float kSidebarW = 128.f;
    constexpr float kRightX = kMargin + kSidebarW + 8.f;
    constexpr float kRowPad = 2.f;
    constexpr float kRowGap = 3.f;
    constexpr float kTargetRowH = 41.5f;
    constexpr float kTargetCategoryH = 27.f;
    constexpr float kProgressW = 92.f;
    constexpr float kCardScale = 1.22f;
    constexpr float kCompactCardScale = 1.1f;
    constexpr float kPillW = 44.f;
    constexpr float kPillH = 25.f;
    constexpr float kPillGap = 4.f;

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
    // Leave some of the game visible around the menu; shrink to fit small screens
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    m_popupW = std::min(winSize.width - 8.f, 466.f);
    m_popupH = std::min(winSize.height - 6.f, 280.f);
    if (!Popup::init(m_popupW, m_popupH)) return false;

    bool revealHints = Mod::get()->getSettingValue<bool>("show-secret-hints");
    m_entries = &getCachedAchievements(revealHints);

    this->setID("achievements-plus-popup");

    // Fit a whole number of rows in each list so nothing is cut in half before you scroll
    float space = m_popupH - kHeaderH - kMargin - 8.f - kRowPad * 2.f;
    auto fitRows = [space](float target) {
        float rows = std::max(1.f, std::round((space + kRowGap) / (target + kRowGap)));
        return (space - (rows - 1.f) * kRowGap) / rows;
    };
    m_rowH = fitRows(kTargetRowH);
    m_categoryH = fitRows(kTargetCategoryH);

    buildDecorations();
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
    int total = static_cast<int>(m_entries->size());
    int earned = 0;
    for (const auto& e : *m_entries) {
        if (e.isEarned) earned++;
    }
    float ratio = total > 0 ? (static_cast<float>(earned) / static_cast<float>(total)) : 0.f;
    float pct = ratio * 100.f;

    float rowY = m_popupH - kHeaderH / 2.f - 1.f;

    // Title sits above the categories, clear of the close button
    auto title = CCLabelBMFont::create("Achievements", "goldFont.fnt");
    title->limitLabelWidth(kSidebarW - 26.f, 0.65f, 0.3f);
    title->setPosition({kMargin + kSidebarW / 2.f + 9.f, rowY});
    m_mainLayer->addChild(title);

    // Small overall progress bar at the start of the toolbar
    float barW = this->progressWidth();
    auto pillBar = uihelp::makePillProgressBar(barW, 17.f, ratio, {46, 24, 11}, {105, 205, 45}, {26, 14, 6}, 230, 240);
    pillBar->setPosition({kRightX + 1.f, rowY});
    m_mainLayer->addChild(pillBar);

    // Rounded down, so it only says 100% when everything is done
    std::string progText = fmt::format("{}/{}  {}%", earned, total, static_cast<int>(pct));
    auto progLbl = CCLabelBMFont::create(progText.c_str(), "bigFont.fnt");
    progLbl->limitLabelWidth(barW - 8.f, 0.3f, 0.15f);
    progLbl->setPosition({kRightX + 1.f + barW / 2.f, rowY + 0.5f});
    m_mainLayer->addChild(progLbl, 3);
}

float AchievementsPlusPopup::progressWidth() const {
    // Shares the space left of the filter buttons with the search box
    float free = m_popupW - kRightX - kMargin - (3 * kPillW + 2 * kPillGap) - 10.f;
    return std::clamp(free * 0.52f, 40.f, kProgressW);
}

void AchievementsPlusPopup::buildDecorations() {
    // Golden corner pieces, like the game's own reward windows
    for (int i = 0; i < 4; ++i) {
        auto corner = CCSprite::createWithSpriteFrameName("rewardCorner_001.png");
        if (!corner) break;
        bool right = (i % 2) == 1;
        bool top = i >= 2;
        if (top && !right) continue; // the close button takes this corner
        corner->setAnchorPoint({right ? 1.f : 0.f, top ? 1.f : 0.f});
        corner->setPosition({right ? m_popupW : 0.f, top ? m_popupH : 0.f});
        corner->setFlipX(right);
        corner->setFlipY(top);
        corner->setScale(0.5f);
        m_mainLayer->addChild(corner, 5);
    }
    // Close button sits on the top-left corner
    if (m_closeBtn && m_closeBtn->getParent()) {
        auto world = m_mainLayer->convertToWorldSpace({10.f, m_popupH - 3.f});
        m_closeBtn->setPosition(m_closeBtn->getParent()->convertToNodeSpace(world));
        m_closeBtn->getParent()->setZOrder(10);
    }
}

void AchievementsPlusPopup::buildSidebar() {
    float sidebarH = m_popupH - kHeaderH - kMargin;
    float scrollW = kSidebarW - 8.f;
    float scrollH = sidebarH - 8.f;

    // Softly rounded dark-brown inset well with outer rim
    auto bg = uihelp::makeFramedBox(kSidebarW, sidebarH, {76, 40, 16}, {36, 18, 8}, 228, 200, 0.72f, 1.4f);
    bg->setPosition({kMargin + kSidebarW / 2.f, kMargin + sidebarH / 2.f});
    m_mainLayer->addChild(bg);

    // Vertically scrollable sidebar with matching rounded stencil clipping
    m_sidebarScroll = ScrollLayer::create({scrollW, scrollH}, true, true);
    m_sidebarScroll->setPosition({kMargin + 4.f + scrollW / 2.f, kMargin + 4.f + scrollH / 2.f});
    m_sidebarScroll->setStencil(uihelp::makeScrollStencil(scrollW, scrollH, 0.60f));
    m_sidebarScroll->setStealingTouches(true);
    m_sidebarScroll->setCancelTouchLimit(8.f);
    m_sidebarScroll->enableTouchClipping(true);
    m_sidebarScroll->enableScrollClipping(true);
    m_mainLayer->addChild(m_sidebarScroll, 1);

    m_sidebarMenu = uihelp::ClippedMenu::create(m_sidebarScroll);
    m_sidebarMenu->setPosition({0.f, 0.f});
    m_sidebarScroll->m_contentLayer->addChild(m_sidebarMenu);

    buildSidebarButtons();
}

void AchievementsPlusPopup::buildSidebarButtons() {
    const auto& cats = achdata::getCategories();
    float scrollW = m_sidebarScroll->getContentWidth();
    float scrollH = m_sidebarScroll->getContentHeight();
    float btnW = scrollW - 4.f;

    float totalH = cats.size() * (m_categoryH + kRowGap) - kRowGap + kRowPad * 2.f;
    float contentH = std::max(scrollH, totalH);
    m_sidebarMenu->setContentSize({scrollW, contentH});
    m_sidebarScroll->m_contentLayer->setContentSize({scrollW, contentH});

    // Count every category in a single pass
    std::vector<std::pair<int, int>> counts(cats.size()); // earned, total
    for (const auto& e : *m_entries) {
        for (size_t i = 0; i < cats.size(); ++i) {
            if (cats[i].id != AchievementCategory::All && cats[i].id != e.category) continue;
            counts[i].second++;
            if (e.isEarned) counts[i].first++;
        }
    }

    m_categoryButtons.clear();
    for (size_t i = 0; i < cats.size(); ++i) {
        const auto& cat = cats[i];
        auto [earned, total] = counts[i];

        auto node = CCNode::create();
        node->setContentSize({btnW, m_categoryH});
        m_categoryButtons.push_back(uihelp::addButtonBg(node, btnW, m_categoryH));
        m_categoryButtons.back().setSelected(cat.id == m_selectedCategory);

        if (auto icon = CCSprite::createWithSpriteFrameName(cat.iconFrame.c_str())) {
            // The path icon has empty space around it, so it needs to be drawn larger
            const float kIconSide = cat.id == AchievementCategory::Paths1 ? 21.f : 16.f;
            icon->setScale(std::min(kIconSide / icon->getContentWidth(), kIconSide / icon->getContentHeight()));
            icon->setPosition({13.f, m_categoryH / 2.f + 1.f});
            node->addChild(icon);
        }

        auto count = CCLabelBMFont::create(fmt::format("{}/{}", earned, total).c_str(), "bigFont.fnt");
        count->setAnchorPoint({1.f, 0.5f});
        count->limitLabelWidth(28.f, 0.23f, 0.14f);
        count->setPosition({btnW - 5.f, m_categoryH / 2.f + 1.f});
        if (total > 0 && earned == total) count->setColor({255, 230, 60});
        node->addChild(count);

        auto name = CCLabelBMFont::create(cat.name.c_str(), "bigFont.fnt");
        name->setAnchorPoint({0.f, 0.5f});
        name->limitLabelWidth(btnW - 33.f - count->getScaledContentWidth(), 0.32f, 0.15f);
        name->setPosition({24.f, m_categoryH / 2.f + 1.f});
        node->addChild(name);

        auto btn = CCMenuItemSpriteExtra::create(
            node,
            this,
            menu_selector(AchievementsPlusPopup::onCategorySelected)
        );
        btn->setTag(static_cast<int>(i));
        btn->m_scaleMultiplier = 1.05f;
        float y = contentH - kRowPad - i * (m_categoryH + kRowGap) - m_categoryH / 2.f;
        btn->setPosition({scrollW / 2.f, y});
        m_sidebarMenu->addChild(btn);
    }

    m_sidebarScroll->scrollToTop();
}

void AchievementsPlusPopup::buildContentArea() {
    float rightW = m_popupW - kRightX - kMargin;
    float toolbarY = m_popupH - kHeaderH / 2.f - 1.f;
    float listH = m_popupH - kHeaderH - kMargin;
    float scrollW = rightW - 8.f;
    float scrollH = listH - 8.f;

    // The search box takes what is left between the progress bar and the filters
    float searchX = kRightX + this->progressWidth() + 6.f;
    float searchW = m_popupW - kMargin - (3 * kPillW + 2 * kPillGap) - 5.f - searchX;
    m_searchInput = TextInput::create(searchW, "Search...", "chatFont.fnt");
    m_searchInput->hideBG();
    auto searchBg = uihelp::makeRoundedBox(searchW, kPillH, {40, 20, 8}, 150, 0.5f);
    searchBg->setPosition({searchX + searchW / 2.f, toolbarY});
    m_mainLayer->addChild(searchBg);
    m_searchInput->setPosition({searchX + searchW / 2.f, toolbarY});
    m_searchInput->setCommonFilter(CommonFilter::Any);
    m_searchInput->setCallback([this](const std::string& text) {
        m_searchQuery = text;
        this->applyFilterAndResetScroll();
    });
    m_mainLayer->addChild(m_searchInput);

    buildFilterButtons();

    // Softly rounded dark-brown cards well with outer rim
    auto listBg = uihelp::makeFramedBox(rightW, listH, {76, 40, 16}, {36, 18, 8}, 228, 200, 0.72f, 1.4f);
    listBg->setPosition({kRightX + rightW / 2.f, kMargin + listH / 2.f});
    m_mainLayer->addChild(listBg);

    // Virtualized vertical ScrollLayer with matching rounded stencil clipping
    m_cardsScroll = ScrollLayer::create({scrollW, scrollH}, true, true);
    m_cardsScroll->setPosition({kRightX + 4.f + scrollW / 2.f, kMargin + 4.f + scrollH / 2.f});
    m_cardsScroll->setStencil(uihelp::makeScrollStencil(scrollW, scrollH, 0.60f));
    m_cardsScroll->setStealingTouches(true);
    m_cardsScroll->setCancelTouchLimit(8.f);
    m_cardsScroll->enableTouchClipping(true);
    m_cardsScroll->enableScrollClipping(true);
    m_mainLayer->addChild(m_cardsScroll, 1);

    applyFilterAndResetScroll();
}

void AchievementsPlusPopup::buildFilterButtons() {
    static constexpr std::array<char const*, 3> kLabels = {"All", "Done", "Left"};

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    menu->setContentSize({m_popupW, m_popupH});
    m_mainLayer->addChild(menu);

    float startX = m_popupW - kMargin - (3 * kPillW + 2 * kPillGap) + kPillW / 2.f;
    float y = m_popupH - kHeaderH / 2.f - 1.f;

    for (int i = 0; i < 3; ++i) {
        auto node = CCNode::create();
        node->setContentSize({kPillW, kPillH});
        m_filterButtons[i] = uihelp::addButtonBg(node, kPillW, kPillH);
        m_filterButtons[i].setSelected(static_cast<int>(m_statusFilter) == i);

        auto label = CCLabelBMFont::create(kLabels[i], "bigFont.fnt");
        label->limitLabelWidth(kPillW - 10.f, 0.45f, 0.2f);
        label->setPosition({kPillW / 2.f, kPillH / 2.f + 1.f});
        node->addChild(label);

        auto btn = CCMenuItemSpriteExtra::create(
            node,
            this,
            menu_selector(AchievementsPlusPopup::onFilterSelected)
        );
        btn->setTag(i);
        btn->setPosition({startX + i * (kPillW + kPillGap), y});
        menu->addChild(btn);
    }
}

void AchievementsPlusPopup::applyFilterAndResetScroll() {
    if (!m_cardsScroll) return;

    bool uncompletedFirst = Mod::get()->getSettingValue<bool>("uncompleted-first");
    m_curCompact = Mod::get()->getSettingValue<bool>("compact-grid");
    m_curShowStatProgress = Mod::get()->getSettingValue<bool>("show-stat-progress");
    m_curUsePlayerColors = Mod::get()->getSettingValue<bool>("use-player-colors");

    float listW = m_cardsScroll->getContentWidth();
    float listH = m_cardsScroll->getContentHeight();

    std::string q = achdata::toLowerASCII(m_searchQuery);

    m_filtered.clear();
    m_filtered.reserve(m_entries->size());

    for (const auto& e : *m_entries) {
        if (m_selectedCategory != AchievementCategory::All && e.category != m_selectedCategory) continue;
        if (m_statusFilter == StatusFilter::Earned && !e.isEarned) continue;
        if (m_statusFilter == StatusFilter::Locked && e.isEarned) continue;
        if (!q.empty() && e.searchText.find(q) == std::string::npos) continue;
        m_filtered.push_back(&e);
    }

    if (uncompletedFirst) {
        std::stable_sort(m_filtered.begin(), m_filtered.end(), [](const AchievementEntry* a, const AchievementEntry* b) {
            return (!a->isEarned && b->isEarned);
        });
    }

    // Clear previously instantiated virtualized cards
    m_activeCards.clear();
    m_visibleStartIdx = -1;
    m_visibleEndIdx = -1;
    m_cardsScroll->m_contentLayer->removeAllChildren();

    // Compute layout metrics for the virtualized grid/list
    m_curCols = m_curCompact ? 2 : 1;
    m_curPadX = 2.f;
    m_curPadY = kRowPad;
    m_curGapX = 4.f;
    m_curGapY = kRowGap;
    m_curCardW = (listW - m_curPadX * 2.f - m_curGapX * (m_curCols - 1)) / static_cast<float>(m_curCols);
    m_curCardScale = m_curCompact ? kCompactCardScale : kCardScale;
    m_curCardH = m_curCompact ? 47.f * m_curCardScale : m_rowH;
    m_curTotalRows = (static_cast<int>(m_filtered.size()) + m_curCols - 1) / m_curCols;

    if (m_filtered.empty()) {
        m_curContentH = listH;
        m_cardsScroll->m_contentLayer->setContentSize({listW, listH});
        m_cardsScroll->scrollToTop();
        m_lastScrollFromTop = m_cardsScroll->getScrollFromTop();

        auto emptyLbl = CCLabelBMFont::create("No achievements match your filter.", "bigFont.fnt");
        emptyLbl->limitLabelWidth(listW - 20.f, 0.4f, 0.2f);
        emptyLbl->setColor({245, 222, 180});
        emptyLbl->setPosition({listW / 2.f, listH / 2.f});
        m_cardsScroll->m_contentLayer->addChild(emptyLbl);
        return;
    }

    float rawH = m_curPadY * 2.f + m_curTotalRows * m_curCardH + std::max(0, m_curTotalRows - 1) * m_curGapY;
    m_curContentH = std::max(listH, rawH);

    m_cardsScroll->m_contentLayer->setContentSize({listW, m_curContentH});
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
        static_cast<int>(std::floor((scrollFromTop + m_cardsScroll->getContentHeight() - m_curPadY) / rowStride)) + 1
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
            m_curCardW / m_curCardScale,
            m_curCardH / m_curCardScale,
            m_curCompact,
            m_curShowStatProgress,
            m_curUsePlayerColors,
            m_cardsScroll
        );
        if (!card) continue;

        int r = i / m_curCols;
        int c = i % m_curCols;
        float x = m_curPadX + c * (m_curCardW + m_curGapX);
        float y = m_curContentH - m_curPadY - (r + 1) * m_curCardH - r * m_curGapY;
        card->setScale(m_curCardScale);

        // Geode's scroll list decides what to hide using each child's position and
        // scale, and gets it wrong for scaled children. So the list holds an
        // unscaled slot, and the scaled card sits inside it.
        auto slot = CCNode::create();
        slot->setContentSize({m_curCardW, m_curCardH});
        slot->setPosition({x, y});
        slot->addChild(card);

        m_cardsScroll->m_contentLayer->addChild(slot);
        m_activeCards.emplace(i, slot);
    }

    m_visibleStartIdx = firstIdx;
    m_visibleEndIdx = endIdx;
}

void AchievementsPlusPopup::onCategorySelected(CCObject* sender) {
    const auto& cats = achdata::getCategories();
    int index = sender->getTag();
    if (index < 0 || index >= static_cast<int>(cats.size()) || cats[index].id == m_selectedCategory) return;

    m_selectedCategory = cats[index].id;
    for (size_t i = 0; i < m_categoryButtons.size(); ++i) {
        m_categoryButtons[i].setSelected(static_cast<int>(i) == index);
    }
    applyFilterAndResetScroll();
}

void AchievementsPlusPopup::onFilterSelected(CCObject* sender) {
    auto filter = static_cast<StatusFilter>(sender->getTag());
    if (m_statusFilter == filter) return;

    m_statusFilter = filter;
    for (int i = 0; i < 3; ++i) {
        m_filterButtons[i].setSelected(sender->getTag() == i);
    }
    applyFilterAndResetScroll();
}
