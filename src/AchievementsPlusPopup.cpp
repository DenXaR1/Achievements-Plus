#include "AchievementsPlusPopup.hpp"
#include "AchievementCard.hpp"

#include <algorithm>

using namespace geode::prelude;

namespace {
    constexpr float kPopupW = 470.f;
    constexpr float kPopupH = 285.f;

    constexpr float kSidebarX = 12.f;
    constexpr float kSidebarY = 12.f;
    constexpr float kSidebarW = 118.f;
    constexpr float kSidebarH = 226.f;

    constexpr float kRightX = 138.f;
    constexpr float kRightW = 320.f;
    constexpr float kListY = 12.f;
    constexpr float kListH = 180.f;

    CCScale9Sprite* makeRoundedBox(float w, float h, ccColor3B color, GLubyte opacity = 235, float scale = 0.35f) {
        auto spr = CCScale9Sprite::create("square02b_001.png");
        spr->setContentSize({w / scale, h / scale});
        spr->setScale(scale);
        spr->setColor(color);
        spr->setOpacity(opacity);
        return spr;
    }

    CCLayerColor* makeRect(float w, float h, ccColor3B color, GLubyte opacity = 255) {
        auto rect = CCLayerColor::create({color.r, color.g, color.b, opacity}, w, h);
        rect->ignoreAnchorPointForPosition(false);
        rect->setAnchorPoint({0.f, 0.5f});
        return rect;
    }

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

    // Subtle corner accents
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

    return true;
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
    ccColor3B fillCol = {110, 235, 130};
    if (usePlayerColors) {
        if (auto gm = GameManager::sharedState()) {
            fillCol = gm->colorForIdx(gm->getPlayerColor());
        }
    }

    float barW = 146.f;
    float barH = 6.5f;
    float barX = 198.f;
    float barY = kPopupH - 28.f;

    auto barBg = makeRect(barW, barH, {18, 24, 38}, 255);
    barBg->setPosition({barX, barY});
    m_mainLayer->addChild(barBg);

    if (pct > 0.f) {
        auto barFill = makeRect(std::max(4.f, barW * (pct / 100.f)), barH, fillCol, 255);
        barFill->setPosition({barX, barY});
        m_mainLayer->addChild(barFill);
    }

    std::string progText = fmt::format("{} / {}  ({:.1f}%)", earned, total, pct);
    auto progLbl = CCLabelBMFont::create(progText.c_str(), "bigFont.fnt");
    progLbl->setScale(0.27f);
    progLbl->setAnchorPoint({0.5f, 0.5f});
    progLbl->setPosition({barX + barW / 2.f, kPopupH - 16.f});
    m_mainLayer->addChild(progLbl);

    // "Vanilla" button on top right
    auto vanillaMenu = CCMenu::create();
    vanillaMenu->setPosition({0.f, 0.f});
    vanillaMenu->setContentSize({kPopupW, kPopupH});
    m_mainLayer->addChild(vanillaMenu);

    auto vanillaSpr = ButtonSprite::create("Vanilla", 46, true, "bigFont.fnt", "GJ_button_05.png", 17.f, 0.34f);
    auto vanillaBtn = CCMenuItemSpriteExtra::create(
        vanillaSpr,
        this,
        menu_selector(AchievementsPlusPopup::onOpenVanilla)
    );
    vanillaBtn->setPosition({kPopupW - 50.f, kPopupH - 22.f});
    vanillaMenu->addChild(vanillaBtn);

    // Thin pixel-exact divider under header
    auto divider = makeRect(kPopupW - 24.f, 1.5f, {105, 145, 210}, 120);
    divider->setPosition({12.f, kPopupH - 40.f});
    m_mainLayer->addChild(divider);
}

void AchievementsPlusPopup::buildSidebar() {
    auto bg = makeRoundedBox(kSidebarW, kSidebarH, {20, 26, 42}, 230, 0.5f);
    bg->setPosition({kSidebarX + kSidebarW / 2.f, kSidebarY + kSidebarH / 2.f});
    m_mainLayer->addChild(bg);

    m_sidebarMenu = CCMenu::create();
    m_sidebarMenu->setPosition({0.f, 0.f});
    m_sidebarMenu->setContentSize({kPopupW, kPopupH});
    m_mainLayer->addChild(m_sidebarMenu);

    rebuildSidebarButtons();
}

void AchievementsPlusPopup::rebuildSidebarButtons() {
    if (!m_sidebarMenu) return;
    m_sidebarMenu->removeAllChildren();

    const auto& cats = achdata::getCategories();
    constexpr float itemH = 16.5f;
    constexpr float gap = 2.f;
    constexpr float topPad = 3.f;
    float btnW = kSidebarW - 6.f;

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
        float ratio = catTotal > 0 ? static_cast<float>(catEarned) / static_cast<float>(catTotal) : 0.f;

        auto node = CCNode::create();
        node->setContentSize({btnW, itemH});
        node->setAnchorPoint({0.5f, 0.5f});

        auto btnBg = makeRoundedBox(
            btnW,
            itemH,
            active ? ccc3(58, 98, 168) : ccc3(30, 40, 62),
            active ? 250 : 210,
            0.22f
        );
        btnBg->setPosition({btnW / 2.f, itemH / 2.f});
        node->addChild(btnBg);

        if (active) {
            auto indicator = makeRect(2.5f, itemH - 5.f, {120, 225, 255}, 255);
            indicator->setPosition({2.f, itemH / 2.f});
            node->addChild(indicator);
        }

        // Icon
        auto icon = CCSprite::createWithSpriteFrameName(cat.iconFrame.c_str());
        if (icon) {
            float maxSide = 11.f;
            float sc = std::min(maxSide / icon->getContentWidth(), maxSide / icon->getContentHeight());
            icon->setScale(sc);
            icon->setPosition({11.f, itemH / 2.f + 0.5f});
            if (cat.useTint) icon->setColor(cat.tint);
            node->addChild(icon);
        }

        // Name
        auto nameLbl = CCLabelBMFont::create(cat.shortName.c_str(), active ? "goldFont.fnt" : "bigFont.fnt");
        nameLbl->setAnchorPoint({0.f, 0.5f});
        nameLbl->limitLabelWidth(btnW - 50.f, active ? 0.28f : 0.20f, 0.13f);
        nameLbl->setPosition({20.f, itemH / 2.f + 0.8f});
        node->addChild(nameLbl);

        // Count
        std::string cnt = fmt::format("{}/{}", catEarned, catTotal);
        auto cntLbl = CCLabelBMFont::create(cnt.c_str(), "chatFont.fnt");
        cntLbl->setAnchorPoint({1.f, 0.5f});
        cntLbl->setScale(0.30f);
        cntLbl->setColor(catEarned == catTotal && catTotal > 0 ? ccc3(120, 245, 145) : ccc3(185, 205, 235));
        cntLbl->setPosition({btnW - 4.f, itemH / 2.f + 0.8f});
        node->addChild(cntLbl);

        // Tiny progress bar along bottom edge
        float barW = btnW - 10.f;
        auto barBg = makeRect(barW, 1.5f, {16, 20, 32}, 220);
        barBg->setPosition({5.f, 1.8f});
        node->addChild(barBg);

        if (ratio > 0.f) {
            auto barFill = makeRect(std::max(2.f, barW * ratio), 1.5f, catEarned == catTotal ? ccc3(110, 235, 130) : ccc3(95, 195, 255), 255);
            barFill->setPosition({5.f, 1.8f});
            node->addChild(barFill);
        }

        auto btn = CCMenuItemSpriteExtra::create(
            node,
            this,
            menu_selector(AchievementsPlusPopup::onCategorySelected)
        );
        btn->setTag(static_cast<int>(cat.id));
        btn->m_scaleMultiplier = 1.03f;
        float y = kSidebarY + kSidebarH - topPad - (static_cast<float>(i) * (itemH + gap)) - itemH / 2.f;
        btn->setPosition({kSidebarX + kSidebarW / 2.f, y});
        m_sidebarMenu->addChild(btn);
    }
}

void AchievementsPlusPopup::buildContentArea() {
    // Search input
    m_searchInput = TextInput::create(176.f, "Search achievements...", "chatFont.fnt");
    m_searchInput->setScale(0.92f);
    m_searchInput->setPosition({kRightX + 82.f, 227.f});
    m_searchInput->setCallback([this](const std::string& text) {
        m_searchQuery = text;
        this->applyFilterAndResetPage();
    });
    m_mainLayer->addChild(m_searchInput);

    // Filter pills menu
    m_filterMenu = CCMenu::create();
    m_filterMenu->setPosition({0.f, 0.f});
    m_filterMenu->setContentSize({kPopupW, kPopupH});
    m_mainLayer->addChild(m_filterMenu);
    rebuildFilterPills();

    // Info label + pagination row (y = 202)
    m_sectionInfoLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_sectionInfoLabel->setScale(0.42f);
    m_sectionInfoLabel->setAnchorPoint({0.f, 0.5f});
    m_sectionInfoLabel->setColor({185, 205, 238});
    m_sectionInfoLabel->setPosition({kRightX + 2.f, 202.f});
    m_mainLayer->addChild(m_sectionInfoLabel);

    auto pageMenu = CCMenu::create();
    pageMenu->setPosition({0.f, 0.f});
    pageMenu->setContentSize({kPopupW, kPopupH});
    m_mainLayer->addChild(pageMenu);

    auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    prevSpr->setScale(0.42f);
    m_prevBtn = CCMenuItemSpriteExtra::create(prevSpr, this, menu_selector(AchievementsPlusPopup::onPrevPage));
    m_prevBtn->setPosition({kRightX + kRightW - 62.f, 202.f});
    pageMenu->addChild(m_prevBtn);

    m_pageLabel = CCLabelBMFont::create("1 / 1", "bigFont.fnt");
    m_pageLabel->setScale(0.26f);
    m_pageLabel->setPosition({kRightX + kRightW - 35.f, 202.f});
    m_mainLayer->addChild(m_pageLabel);

    auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setFlipX(true);
    nextSpr->setScale(0.42f);
    m_nextBtn = CCMenuItemSpriteExtra::create(nextSpr, this, menu_selector(AchievementsPlusPopup::onNextPage));
    m_nextBtn->setPosition({kRightX + kRightW - 8.f, 202.f});
    pageMenu->addChild(m_nextBtn);

    // Cards container background
    auto listBg = makeRoundedBox(kRightW, kListH, {16, 22, 36}, 220, 0.5f);
    listBg->setPosition({kRightX + kRightW / 2.f, kListY + kListH / 2.f});
    m_mainLayer->addChild(listBg);

    // Cards container (no ScrollLayer needed — instant page swaps, zero clipping bugs!)
    m_cardsContainer = CCNode::create();
    m_cardsContainer->setPosition({kRightX, kListY});
    m_cardsContainer->setContentSize({kRightW, kListH});
    m_mainLayer->addChild(m_cardsContainer);

    applyFilterAndResetPage();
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

        ccColor3B bgCol = {30, 40, 62};
        if (active) {
            bgCol = (kPills[i].filter == StatusFilter::Earned) ? ccc3(48, 134, 74) : ccc3(60, 104, 182);
        }
        auto bg = makeRoundedBox(pillW, pillH, bgCol, active ? 255 : 220, 0.28f);
        bg->setPosition({pillW / 2.f, pillH / 2.f});
        node->addChild(bg);

        auto lbl = CCLabelBMFont::create(kPills[i].label, active ? "goldFont.fnt" : "bigFont.fnt");
        lbl->setScale(active ? 0.34f : 0.24f);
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

void AchievementsPlusPopup::applyFilterAndResetPage() {
    bool uncompletedFirst = Mod::get()->getSettingValue<bool>("uncompleted-first");
    bool compact = Mod::get()->getSettingValue<bool>("compact-grid");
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

    int perPage = compact ? 6 : 4;
    m_totalPages = std::max(1, (static_cast<int>(m_filtered.size()) + perPage - 1) / perPage);
    m_currentPage = 0;

    if (m_sectionInfoLabel) {
        const auto& meta = achdata::getCategoryMeta(m_selectedCategory);
        std::string info = fmt::format("{}  ({}/{})", meta.name, catDone, catTotal);
        m_sectionInfoLabel->setString(info.c_str());
    }

    renderCurrentPage();
}

void AchievementsPlusPopup::renderCurrentPage() {
    if (!m_cardsContainer) return;
    m_cardsContainer->removeAllChildren();

    bool compact = Mod::get()->getSettingValue<bool>("compact-grid");
    bool showStatProgress = Mod::get()->getSettingValue<bool>("show-stat-progress");
    bool usePlayerColors = Mod::get()->getSettingValue<bool>("use-player-colors");
    bool showCategoryTag = (m_selectedCategory == AchievementCategory::All);

    if (m_pageLabel) {
        std::string p = fmt::format("{} / {}", m_currentPage + 1, m_totalPages);
        m_pageLabel->setString(p.c_str());
    }
    if (m_prevBtn) {
        m_prevBtn->setEnabled(m_currentPage > 0);
        m_prevBtn->setOpacity(m_currentPage > 0 ? 255 : 90);
    }
    if (m_nextBtn) {
        m_nextBtn->setEnabled(m_currentPage + 1 < m_totalPages);
        m_nextBtn->setOpacity(m_currentPage + 1 < m_totalPages ? 255 : 90);
    }

    if (m_filtered.empty()) {
        auto emptyLbl = CCLabelBMFont::create("No achievements match your filter.", "bigFont.fnt");
        emptyLbl->setScale(0.34f);
        emptyLbl->setColor({170, 185, 215});
        emptyLbl->setPosition({kRightW / 2.f, kListH / 2.f});
        m_cardsContainer->addChild(emptyLbl);
        return;
    }

    int cols = compact ? 2 : 1;
    int rows = compact ? 3 : 4;
    int perPage = cols * rows;

    float padX = 5.f;
    float padY = 4.f;
    float gapX = 5.f;
    float gapY = compact ? 4.f : 3.f;
    float cardW = (kRightW - padX * 2.f - gapX * (cols - 1)) / static_cast<float>(cols);
    float cardH = (kListH - padY * 2.f - gapY * (rows - 1)) / static_cast<float>(rows);

    int startIdx = m_currentPage * perPage;
    int endIdx = std::min(static_cast<int>(m_filtered.size()), startIdx + perPage);

    for (int i = startIdx; i < endIdx; ++i) {
        int localIdx = i - startIdx;
        int r = localIdx / cols;
        int c = localIdx % cols;

        auto card = AchievementCard::create(
            *m_filtered[i],
            cardW,
            cardH,
            compact,
            showCategoryTag,
            showStatProgress,
            usePlayerColors
        );
        if (!card) continue;

        float x = padX + c * (cardW + gapX);
        float y = kListH - padY - (r + 1) * cardH - r * gapY;
        card->setPosition({x, y});
        m_cardsContainer->addChild(card);
    }
}

void AchievementsPlusPopup::onCategorySelected(CCObject* sender) {
    auto cat = static_cast<AchievementCategory>(sender->getTag());
    if (m_selectedCategory == cat) return;
    m_selectedCategory = cat;
    rebuildSidebarButtons();
    applyFilterAndResetPage();
}

void AchievementsPlusPopup::onFilterSelected(CCObject* sender) {
    auto filter = static_cast<StatusFilter>(sender->getTag());
    if (m_statusFilter == filter) return;
    m_statusFilter = filter;
    rebuildFilterPills();
    applyFilterAndResetPage();
}

void AchievementsPlusPopup::onPrevPage(CCObject* sender) {
    if (m_currentPage <= 0) return;
    m_currentPage--;
    renderCurrentPage();
}

void AchievementsPlusPopup::onNextPage(CCObject* sender) {
    if (m_currentPage + 1 >= m_totalPages) return;
    m_currentPage++;
    renderCurrentPage();
}

void AchievementsPlusPopup::onOpenVanilla(CCObject* sender) {
    if (auto page = AchievementsLayer::create()) {
        page->showLayer(false);
    }
}
