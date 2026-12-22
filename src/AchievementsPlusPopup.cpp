#include "AchievementsPlusPopup.hpp"
#include "AchievementCard.hpp"
#include "UIHelpers.hpp"

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace {
    constexpr float kMargin = 8.f;
    constexpr float kHeaderH = 44.f;
    constexpr float kSidebarW = 150.f;
    constexpr float kRightX = kMargin + kSidebarW + 8.f;
    constexpr float kSidebarItemScale = 1.2f;
    constexpr float kCardScale = 1.22f;
    constexpr float kCompactCardScale = 1.1f;
    constexpr float kPillW = 48.f;
    constexpr float kPillH = 24.f;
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
    // Fill as much of the screen as possible
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    m_popupW = std::clamp(winSize.width - 16.f, 460.f, 610.f);
    m_popupH = std::min(winSize.height - 6.f, 314.f);
    if (!Popup::init(m_popupW, m_popupH)) return false;

    bool revealHints = Mod::get()->getSettingValue<bool>("show-secret-hints");
    m_allAchievements = getCachedAchievements(revealHints);

    this->setID("achievements-plus-popup");
    this->setZOrder(100);

    // Keep the close button inside the frame so it never goes off screen
    if (m_closeBtn && m_closeBtn->getParent()) {
        auto world = m_mainLayer->convertToWorldSpace({22.f, m_popupH - 22.f});
        m_closeBtn->setPosition(m_closeBtn->getParent()->convertToNodeSpace(world));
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
    float ratio = total > 0 ? (static_cast<float>(earned) / static_cast<float>(total)) : 0.f;
    float pct = ratio * 100.f;

    auto title = CCLabelBMFont::create("Achievements", "goldFont.fnt");
    title->setAnchorPoint({0.f, 0.5f});
    title->limitLabelWidth(126.f, 0.75f, 0.3f);
    title->setPosition({44.f, m_popupH - 22.f});
    m_mainLayer->addChild(title);

    // Vanilla pill-shaped overall progress bar with text centered inside (like Pause Menu)
    bool usePlayerColors = Mod::get()->getSettingValue<bool>("use-player-colors");
    ccColor3B fillCol = {122, 240, 62};
    if (usePlayerColors) {
        if (auto gm = GameManager::sharedState()) {
            fillCol = gm->colorForIdx(gm->getPlayerColor());
        }
    }

    float barX = 180.f;
    float barW = m_popupW - barX - 98.f;
    float barH = 15.f;
    float barY = m_popupH - 22.f;

    // Darken very light player colors so the white text stays readable
    if (fillCol.r + fillCol.g + fillCol.b > 500) {
        fillCol = ccc3(fillCol.r * 0.55f, fillCol.g * 0.55f, fillCol.b * 0.55f);
    }

    auto pillBar = uihelp::makePillProgressBar(barW, barH, ratio, {46, 24, 11}, fillCol, {26, 14, 6}, 230, 240);
    pillBar->setPosition({barX, barY});
    m_mainLayer->addChild(pillBar);

    std::string progText = fmt::format("{} / {}  ({:.1f}%)", earned, total, pct);
    auto progLbl = CCLabelBMFont::create(progText.c_str(), "bigFont.fnt");
    progLbl->setScale(0.32f);
    progLbl->setAnchorPoint({0.5f, 0.5f});
    progLbl->setPosition({barX + barW / 2.f, barY + 0.3f});
    m_mainLayer->addChild(progLbl, 3);

    // Classic green "Vanilla" button on top right
    auto vanillaMenu = CCMenu::create();
    vanillaMenu->setPosition({0.f, 0.f});
    vanillaMenu->setContentSize({m_popupW, m_popupH});
    m_mainLayer->addChild(vanillaMenu);

    auto vanillaSpr = ButtonSprite::create("Vanilla", 50, true, "goldFont.fnt", "GJ_button_01.png", 26.f, 0.6f);
    auto vanillaBtn = CCMenuItemSpriteExtra::create(
        vanillaSpr,
        this,
        menu_selector(AchievementsPlusPopup::onOpenVanilla)
    );
    vanillaBtn->setPosition({m_popupW - 48.f, m_popupH - 22.f});
    vanillaMenu->addChild(vanillaBtn);

    // Soft rounded capsule divider under header
    auto divider = uihelp::makeCapsule(m_popupW - 28.f, 2.f, {64, 34, 14}, 190);
    divider->setPosition({14.f, m_popupH - kHeaderH});
    m_mainLayer->addChild(divider);
}

void AchievementsPlusPopup::buildSidebar() {
    float sidebarH = m_popupH - kHeaderH - kMargin - 4.f;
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

    rebuildSidebarButtons();
}

void AchievementsPlusPopup::rebuildSidebarButtons() {
    if (!m_sidebarScroll || !m_sidebarMenu) return;

    const auto& cats = achdata::getCategories();
    float scrollW = m_sidebarScroll->getContentWidth();
    float scrollH = m_sidebarScroll->getContentHeight();
    constexpr float itemH = 27.5f;
    constexpr float gap = 3.5f;
    constexpr float padY = 3.f;
    float btnW = (scrollW - 2.f) / kSidebarItemScale;
    float slotH = itemH * kSidebarItemScale;

    float totalH = padY * 2.f + static_cast<float>(cats.size()) * slotH + std::max(0, static_cast<int>(cats.size()) - 1) * gap;
    float contentH = std::max(scrollH, totalH);

    m_sidebarMenu->removeAllChildren();
    m_sidebarMenu->setContentSize({scrollW, contentH});
    m_sidebarScroll->m_contentLayer->setContentSize({scrollW, contentH});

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

        ccColor3B btnCol = ccc3(122, 68, 30);
        ccColor3B borderCol = ccc3(52, 26, 10);
        if (active) {
            btnCol = ccc3(192, 118, 34);
            borderCol = ccc3(78, 42, 12);
        } else if (completed) {
            btnCol = ccc3(58, 114, 46);
            borderCol = ccc3(24, 54, 18);
        }

        auto btnBg = uihelp::makeFramedBox(btnW, itemH, btnCol, borderCol, active ? 255 : 238, 220, 0.43f, 1.2f);
        btnBg->setPosition({btnW / 2.f, itemH / 2.f});
        node->addChild(btnBg);

        if (active) {
            auto indicator = uihelp::makeVerticalPill(3.f, itemH - 10.f, {255, 226, 82}, 255);
            indicator->setPosition({5.f, itemH / 2.f});
            node->addChild(indicator);
        }

        // Category icon
        auto icon = CCSprite::createWithSpriteFrameName(cat.iconFrame.c_str());
        if (icon) {
            float maxSide = 14.5f;
            float sc = std::min(maxSide / icon->getContentWidth(), maxSide / icon->getContentHeight());
            icon->setScale(sc);
            icon->setPosition({14.5f, itemH / 2.f + 1.8f});
            if (cat.useTint) icon->setColor(cat.tint);
            node->addChild(icon);
        }

        // Count
        std::string cnt = fmt::format("{}/{}", catEarned, catTotal);
        auto cntLbl = CCLabelBMFont::create(cnt.c_str(), "chatFont.fnt");
        cntLbl->setAnchorPoint({1.f, 0.5f});
        cntLbl->setScale(0.30f);
        cntLbl->setColor(completed ? ccc3(172, 255, 118) : ccc3(252, 232, 192));
        cntLbl->setPosition({btnW - 5.f, itemH / 2.f + 2.2f});
        node->addChild(cntLbl);

        // Name
        auto nameLbl = CCLabelBMFont::create(cat.shortName.c_str(), active ? "goldFont.fnt" : "bigFont.fnt");
        nameLbl->setAnchorPoint({0.f, 0.5f});
        nameLbl->limitLabelWidth(btnW - 36.f - cntLbl->getScaledContentWidth(), active ? 0.32f : 0.23f, 0.14f);
        nameLbl->setPosition({25.f, itemH / 2.f + 2.2f});
        node->addChild(nameLbl);

        // Rounded mini pill progress bar along bottom edge
        float barW = btnW - 14.f;
        ccColor3B barFillCol = completed ? ccc3(132, 242, 68) : ccc3(255, 202, 56);
        ccColor3B barTroughCol = completed ? ccc3(24, 56, 18) : ccc3(48, 25, 11);
        ccColor3B barOutCol = completed ? ccc3(14, 34, 10) : ccc3(28, 14, 6);
        auto bar = uihelp::makePillProgressBar(barW, 3.8f, ratio, barTroughCol, barFillCol, barOutCol);
        bar->setPosition({7.f, 4.8f});
        node->addChild(bar);

        auto btn = CCMenuItemSpriteExtra::create(
            node,
            this,
            menu_selector(AchievementsPlusPopup::onCategorySelected)
        );
        btn->setTag(static_cast<int>(cat.id));
        node->setScale(kSidebarItemScale);
        btn->setContentSize(node->getScaledContentSize());
        node->setPosition(btn->getContentSize() / 2);
        btn->m_scaleMultiplier = 1.03f;
        float y = contentH - padY - (static_cast<float>(i) * (slotH + gap)) - slotH / 2.f;
        btn->setPosition({scrollW / 2.f, y});
        m_sidebarMenu->addChild(btn);
    }

    m_sidebarScroll->scrollToFromTop(m_sidebarScrollOffset);
}

void AchievementsPlusPopup::buildContentArea() {
    float rightW = m_popupW - kRightX - kMargin;
    float toolbarY = m_popupH - kHeaderH - 18.f;
    float infoY = toolbarY - 22.f;
    float listH = infoY - 9.f - kMargin;
    float scrollW = rightW - 8.f;
    float scrollH = listH - 8.f;

    // The search box takes whatever the filter tabs leave free
    float searchW = rightW - (3 * kPillW + 2 * kPillGap) - 6.f;
    m_searchInput = TextInput::create(searchW, "Search...", "chatFont.fnt");
    if (auto inputBg = m_searchInput->getBGSprite()) {
        inputBg->setScaleMultiplier(0.62f);
    }
    m_searchInput->setPosition({kRightX + searchW / 2.f, toolbarY});
    m_searchInput->setCallback([this](const std::string& text) {
        m_searchQuery = text;
        this->applyFilterAndResetScroll();
    });
    m_mainLayer->addChild(m_searchInput);

    // Rounded beveled vanilla GD filter tabs (matching GD Options menu tabs)
    m_filterMenu = CCMenu::create();
    m_filterMenu->setPosition({0.f, 0.f});
    m_filterMenu->setContentSize({m_popupW, m_popupH});
    m_mainLayer->addChild(m_filterMenu);
    rebuildFilterPills();

    // Section title & filtered result count row
    m_sectionInfoLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_sectionInfoLabel->setScale(0.55f);
    m_sectionInfoLabel->setAnchorPoint({0.f, 0.5f});
    m_sectionInfoLabel->setColor({255, 236, 198});
    m_sectionInfoLabel->setPosition({kRightX + 4.f, infoY});
    m_mainLayer->addChild(m_sectionInfoLabel);

    m_resultCountLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_resultCountLabel->setScale(0.48f);
    m_resultCountLabel->setAnchorPoint({1.f, 0.5f});
    m_resultCountLabel->setColor({244, 212, 148});
    m_resultCountLabel->setPosition({kRightX + rightW - 5.f, infoY});
    m_mainLayer->addChild(m_resultCountLabel);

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

void AchievementsPlusPopup::rebuildFilterPills() {
    if (!m_filterMenu) return;
    m_filterMenu->removeAllChildren();

    struct Pill {
        StatusFilter filter;
        const char* label;
        const char* activeTexture;
    };
    static const Pill kPills[] = {
        {StatusFilter::All, "All", "GJ_button_02.png"},      // Cyan (matches active GD Options tab)
        {StatusFilter::Earned, "Done", "GJ_button_01.png"},  // Green
        {StatusFilter::Locked, "Left", "GJ_button_06.png"},  // Red
    };

    float startX = m_popupW - kMargin - (3 * kPillW + 2 * kPillGap) + kPillW / 2.f;
    float y = m_popupH - kHeaderH - 18.f;

    for (int i = 0; i < 3; ++i) {
        bool active = (m_statusFilter == kPills[i].filter);
        const char* tex = active ? kPills[i].activeTexture : "GJ_button_05.png";
        const char* font = active ? "goldFont.fnt" : "bigFont.fnt";
        float fontScale = active ? 0.5f : 0.38f;

        auto spr = ButtonSprite::create(kPills[i].label, 36, true, font, tex, 26.f, fontScale);
        auto holder = CCNode::create();
        holder->setContentSize({kPillW, kPillH});
        spr->setScale(std::min(kPillW / spr->getContentWidth(), kPillH / spr->getContentHeight()));
        spr->setPosition({kPillW / 2.f, kPillH / 2.f});
        holder->addChild(spr);
        auto btn = CCMenuItemSpriteExtra::create(
            holder,
            this,
            menu_selector(AchievementsPlusPopup::onFilterSelected)
        );
        btn->setTag(static_cast<int>(kPills[i].filter));
        btn->setPosition({startX + i * (kPillW + kPillGap), y});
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

    float listW = m_cardsScroll->getContentWidth();
    float listH = m_cardsScroll->getContentHeight();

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
    m_curGapY = m_curCompact ? 4.f : 4.f;
    m_curCardW = (listW - m_curPadX * 2.f - m_curGapX * (m_curCols - 1)) / static_cast<float>(m_curCols);
    m_curCardScale = m_curCompact ? kCompactCardScale : kCardScale;
    m_curCardH = (m_curCompact ? 53.f : 44.f) * m_curCardScale;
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
        card->setScale(m_curCardScale);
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
