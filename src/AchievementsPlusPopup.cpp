#include "AchievementsPlusPopup.hpp"
#include "AchievementCard.hpp"

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace {
    constexpr float kPopupW = 480.f;
    constexpr float kPopupH = 295.f;
    constexpr float kSidebarX = 12.f;
    constexpr float kSidebarW = 124.f;
    constexpr float kPanelY = 14.f;
    constexpr float kPanelH = 228.f;
    constexpr float kRightX = 144.f;
    constexpr float kRightW = 324.f;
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
    m_allAchievements = achdata::loadAllAchievements(revealHints);

    this->setID("achievements-plus-popup");
    this->setZOrder(100);

    // Decorative corner accents
    for (int i = 0; i < 4; ++i) {
        auto corner = CCSprite::createWithSpriteFrameName("dailyLevelCorner_001.png");
        if (!corner) break;
        bool right = (i == 1 || i == 3);
        bool top = (i == 2 || i == 3);
        corner->setAnchorPoint({right ? 1.f : 0.f, top ? 1.f : 0.f});
        corner->setPosition({right ? kPopupW : 0.f, top ? kPopupH : 0.f});
        corner->setFlipX(right);
        corner->setFlipY(top);
        corner->setScale(0.7f);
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
    title->setScale(0.72f);
    title->setPosition({34.f, kPopupH - 22.f});
    m_mainLayer->addChild(title);

    // Overall progress pill + bar
    bool usePlayerColors = Mod::get()->getSettingValue<bool>("use-player-colors");
    ccColor3B fillCol = {110, 235, 130};
    if (usePlayerColors) {
        if (auto gm = GameManager::sharedState()) {
            fillCol = gm->colorForIdx(gm->getPlayerColor());
        }
    }

    float barW = 148.f;
    float barH = 8.f;
    float barX = 212.f;
    float barY = kPopupH - 27.f;

    auto barBg = CCScale9Sprite::create("square02b_001.png");
    barBg->setContentSize({barW, barH});
    barBg->setAnchorPoint({0.f, 0.5f});
    barBg->setPosition({barX, barY});
    barBg->setColor({18, 24, 38});
    m_mainLayer->addChild(barBg);

    if (pct > 0.f) {
        auto barFill = CCScale9Sprite::create("square02b_001.png");
        barFill->setContentSize({std::max(5.f, barW * (pct / 100.f)), barH});
        barFill->setAnchorPoint({0.f, 0.5f});
        barFill->setPosition({barX, barY});
        barFill->setColor(fillCol);
        m_mainLayer->addChild(barFill);
    }

    std::string progText = fmt::format("{} / {}  ({:.1f}%)", earned, total, pct);
    auto progLbl = CCLabelBMFont::create(progText.c_str(), "bigFont.fnt");
    progLbl->setScale(0.28f);
    progLbl->setAnchorPoint({0.5f, 0.5f});
    progLbl->setPosition({barX + barW / 2.f, kPopupH - 16.f});
    m_mainLayer->addChild(progLbl);

    // Subtle "Vanilla" button to open the original GD dialog
    auto vanillaMenu = CCMenu::create();
    vanillaMenu->setPosition({0.f, 0.f});
    vanillaMenu->setContentSize({kPopupW, kPopupH});
    m_mainLayer->addChild(vanillaMenu);

    auto vanillaSpr = ButtonSprite::create("Vanilla", 48, true, "bigFont.fnt", "GJ_button_05.png", 18.f, 0.34f);
    auto vanillaBtn = CCMenuItemSpriteExtra::create(
        vanillaSpr,
        this,
        menu_selector(AchievementsPlusPopup::onOpenVanilla)
    );
    vanillaBtn->setPosition({kPopupW - 56.f, kPopupH - 22.f});
    vanillaMenu->addChild(vanillaBtn);

    // Divider line under header
    auto divider = CCScale9Sprite::create("square02b_001.png");
    divider->setContentSize({kPopupW - 24.f, 2.f});
    divider->setPosition({kPopupW / 2.f, kPopupH - 42.f});
    divider->setColor({90, 125, 185});
    divider->setOpacity(110);
    m_mainLayer->addChild(divider);
}

void AchievementsPlusPopup::buildSidebar() {
    auto bg = CCScale9Sprite::create("square02b_001.png");
    bg->setContentSize({kSidebarW, kPanelH});
    bg->setAnchorPoint({0.f, 0.f});
    bg->setPosition({kSidebarX, kPanelY});
    bg->setColor({20, 26, 42});
    bg->setOpacity(225);
    m_mainLayer->addChild(bg);

    m_sidebarScroll = ScrollLayer::create({kSidebarW - 4.f, kPanelH - 8.f});
    m_sidebarScroll->setPosition({kSidebarX + 2.f, kPanelY + 4.f});
    m_mainLayer->addChild(m_sidebarScroll);

    rebuildSidebarButtons();
}

void AchievementsPlusPopup::rebuildSidebarButtons() {
    if (!m_sidebarScroll) return;
    auto content = m_sidebarScroll->m_contentLayer;
    content->removeAllChildren();

    const auto& cats = achdata::getCategories();
    constexpr float itemH = 29.f;
    constexpr float gap = 3.f;
    float totalH = std::max(kPanelH - 8.f, static_cast<float>(cats.size()) * (itemH + gap) + 6.f);
    content->setContentSize({kSidebarW - 4.f, totalH});

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    menu->setContentSize(content->getContentSize());
    content->addChild(menu);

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

        float btnW = kSidebarW - 10.f;
        auto node = CCNode::create();
        node->setContentSize({btnW, itemH});
        node->setAnchorPoint({0.5f, 0.5f});

        auto btnBg = CCScale9Sprite::create("square02b_001.png");
        btnBg->setContentSize({btnW, itemH});
        btnBg->setPosition({btnW / 2.f, itemH / 2.f});
        btnBg->setColor(active ? ccc3(58, 96, 165) : ccc3(32, 42, 66));
        btnBg->setOpacity(active ? 250 : 205);
        node->addChild(btnBg);

        if (active) {
            auto indicator = CCScale9Sprite::create("square02b_001.png");
            indicator->setContentSize({3.f, itemH - 8.f});
            indicator->setPosition({3.5f, itemH / 2.f});
            indicator->setColor({115, 225, 255});
            node->addChild(indicator);
        }

        // Icon
        auto icon = CCSprite::createWithSpriteFrameName(cat.iconFrame.c_str());
        if (icon) {
            float maxSide = 15.f;
            float sc = std::min(maxSide / icon->getContentWidth(), maxSide / icon->getContentHeight());
            icon->setScale(sc);
            icon->setPosition({14.f, itemH / 2.f + 1.5f});
            if (cat.useTint) icon->setColor(cat.tint);
            node->addChild(icon);
        }

        // Name
        auto nameLbl = CCLabelBMFont::create(cat.shortName.c_str(), active ? "goldFont.fnt" : "bigFont.fnt");
        nameLbl->setAnchorPoint({0.f, 0.5f});
        nameLbl->limitLabelWidth(btnW - 60.f, active ? 0.34f : 0.25f, 0.16f);
        nameLbl->setPosition({26.f, itemH / 2.f + 2.f});
        node->addChild(nameLbl);

        // Count
        std::string cnt = fmt::format("{}/{}", catEarned, catTotal);
        auto cntLbl = CCLabelBMFont::create(cnt.c_str(), "chatFont.fnt");
        cntLbl->setAnchorPoint({1.f, 0.5f});
        cntLbl->setScale(0.36f);
        cntLbl->setColor(catEarned == catTotal && catTotal > 0 ? ccc3(120, 245, 145) : ccc3(185, 205, 235));
        cntLbl->setPosition({btnW - 5.f, itemH / 2.f + 2.f});
        node->addChild(cntLbl);

        // Mini progress bar along bottom edge
        float barW = btnW - 14.f;
        auto barBg = CCScale9Sprite::create("square02b_001.png");
        barBg->setContentSize({barW, 2.5f});
        barBg->setAnchorPoint({0.f, 0.5f});
        barBg->setPosition({7.f, 4.f});
        barBg->setColor({18, 22, 34});
        node->addChild(barBg);

        if (ratio > 0.f) {
            auto barFill = CCScale9Sprite::create("square02b_001.png");
            barFill->setContentSize({std::max(2.f, barW * ratio), 2.5f});
            barFill->setAnchorPoint({0.f, 0.5f});
            barFill->setPosition({7.f, 4.f});
            barFill->setColor(catEarned == catTotal ? ccc3(110, 235, 130) : ccc3(95, 195, 255));
            node->addChild(barFill);
        }

        auto btn = CCMenuItemSpriteExtra::create(
            node,
            this,
            menu_selector(AchievementsPlusPopup::onCategorySelected)
        );
        btn->setTag(static_cast<int>(cat.id));
        btn->m_scaleMultiplier = 1.03f;
        float y = totalH - 4.f - (static_cast<float>(i) * (itemH + gap)) - itemH / 2.f;
        btn->setPosition({(kSidebarW - 4.f) / 2.f, y});
        menu->addChild(btn);
    }

    m_sidebarScroll->moveToTop();
}

void AchievementsPlusPopup::buildContentArea() {
    // Search input
    m_searchInput = TextInput::create(182.f, "Search achievements...", "chatFont.fnt");
    m_searchInput->setScale(0.95f);
    m_searchInput->setPosition({kRightX + 86.f, kPanelY + kPanelH - 13.f});
    m_searchInput->setCallback([this](const std::string& text) {
        m_searchQuery = text;
        this->rebuildList();
    });
    m_mainLayer->addChild(m_searchInput);

    // Filter pills menu
    m_filterMenu = CCMenu::create();
    m_filterMenu->setPosition({0.f, 0.f});
    m_filterMenu->setContentSize({kPopupW, kPopupH});
    m_mainLayer->addChild(m_filterMenu);
    rebuildFilterPills();

    // Active category / result count label
    m_sectionInfoLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_sectionInfoLabel->setScale(0.46f);
    m_sectionInfoLabel->setAnchorPoint({0.f, 0.5f});
    m_sectionInfoLabel->setColor({185, 205, 238});
    m_sectionInfoLabel->setPosition({kRightX + 2.f, kPanelY + kPanelH - 32.f});
    m_mainLayer->addChild(m_sectionInfoLabel);

    // Scroll list background
    float listH = kPanelH - 42.f;
    auto listBg = CCScale9Sprite::create("square02b_001.png");
    listBg->setContentSize({kRightW, listH});
    listBg->setAnchorPoint({0.f, 0.f});
    listBg->setPosition({kRightX, kPanelY});
    listBg->setColor({16, 22, 36});
    listBg->setOpacity(210);
    m_mainLayer->addChild(listBg);

    m_listScroll = ScrollLayer::create({kRightW - 4.f, listH - 4.f});
    m_listScroll->setPosition({kRightX + 2.f, kPanelY + 2.f});
    m_mainLayer->addChild(m_listScroll);

    rebuildList();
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

    float pillW = 44.f;
    float pillH = 22.f;
    float gap = 4.f;
    float startX = kRightX + kRightW - (3 * pillW + 2 * gap) + pillW / 2.f;
    float y = kPanelY + kPanelH - 13.f;

    for (int i = 0; i < 3; ++i) {
        bool active = (m_statusFilter == kPills[i].filter);
        auto node = CCNode::create();
        node->setContentSize({pillW, pillH});
        node->setAnchorPoint({0.5f, 0.5f});

        auto bg = CCScale9Sprite::create("square02b_001.png");
        bg->setContentSize({pillW, pillH});
        bg->setPosition({pillW / 2.f, pillH / 2.f});
        if (active) {
            bg->setColor(kPills[i].filter == StatusFilter::Earned ? ccc3(52, 138, 78) : ccc3(64, 108, 185));
            bg->setOpacity(255);
        } else {
            bg->setColor({32, 42, 66});
            bg->setOpacity(215);
        }
        node->addChild(bg);

        auto lbl = CCLabelBMFont::create(kPills[i].label, active ? "goldFont.fnt" : "bigFont.fnt");
        lbl->setScale(active ? 0.38f : 0.28f);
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

void AchievementsPlusPopup::rebuildList() {
    if (!m_listScroll) return;

    auto content = m_listScroll->m_contentLayer;
    content->removeAllChildren();

    bool compact = Mod::get()->getSettingValue<bool>("compact-grid");
    bool uncompletedFirst = Mod::get()->getSettingValue<bool>("uncompleted-first");
    bool showStatProgress = Mod::get()->getSettingValue<bool>("show-stat-progress");
    bool usePlayerColors = Mod::get()->getSettingValue<bool>("use-player-colors");

    std::string q = achdata::toLowerASCII(m_searchQuery);

    std::vector<const AchievementEntry*> filtered;
    filtered.reserve(m_allAchievements.size());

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

        filtered.push_back(&e);
    }

    if (uncompletedFirst) {
        std::stable_sort(filtered.begin(), filtered.end(), [](const AchievementEntry* a, const AchievementEntry* b) {
            return (!a->isEarned && b->isEarned);
        });
    }

    if (m_sectionInfoLabel) {
        const auto& meta = achdata::getCategoryMeta(m_selectedCategory);
        std::string info = fmt::format("{}  -  {} / {} completed  (showing {})", meta.name, catDone, catTotal, filtered.size());
        m_sectionInfoLabel->setString(info.c_str());
    }

    float viewW = kRightW - 4.f;
    float viewH = kPanelH - 46.f;

    if (filtered.empty()) {
        content->setContentSize({viewW, viewH});
        auto emptyLbl = CCLabelBMFont::create("No achievements match your filter.", "bigFont.fnt");
        emptyLbl->setScale(0.38f);
        emptyLbl->setColor({170, 185, 215});
        emptyLbl->setPosition({viewW / 2.f, viewH / 2.f});
        content->addChild(emptyLbl);
        m_listScroll->moveToTop();
        return;
    }

    int cols = compact ? 2 : 1;
    float padX = 5.f;
    float padY = 5.f;
    float gapX = 5.f;
    float gapY = 5.f;
    float cardW = (viewW - padX * 2.f - gapX * (cols - 1)) / static_cast<float>(cols);
    float cardH = compact ? 74.f : 52.f;

    int rows = (static_cast<int>(filtered.size()) + cols - 1) / cols;
    float totalH = std::max(viewH, padY * 2.f + rows * cardH + std::max(0, rows - 1) * gapY);
    content->setContentSize({viewW, totalH});

    bool showCategoryTag = (m_selectedCategory == AchievementCategory::All);

    for (size_t i = 0; i < filtered.size(); ++i) {
        int r = static_cast<int>(i) / cols;
        int c = static_cast<int>(i) % cols;

        auto card = AchievementCard::create(
            *filtered[i],
            cardW,
            cardH,
            compact,
            showCategoryTag,
            showStatProgress,
            usePlayerColors
        );
        if (!card) continue;

        float x = padX + c * (cardW + gapX);
        float y = totalH - padY - (r + 1) * cardH - r * gapY;
        card->setPosition({x, y});
        content->addChild(card);
    }

    m_listScroll->moveToTop();
}

void AchievementsPlusPopup::onCategorySelected(CCObject* sender) {
    auto cat = static_cast<AchievementCategory>(sender->getTag());
    if (m_selectedCategory == cat) return;
    m_selectedCategory = cat;
    rebuildSidebarButtons();
    rebuildList();
}

void AchievementsPlusPopup::onFilterSelected(CCObject* sender) {
    auto filter = static_cast<StatusFilter>(sender->getTag());
    if (m_statusFilter == filter) return;
    m_statusFilter = filter;
    rebuildFilterPills();
    rebuildList();
}

void AchievementsPlusPopup::onOpenVanilla(CCObject* sender) {
    if (auto page = AchievementsLayer::create()) {
        page->showLayer(false);
    }
}
