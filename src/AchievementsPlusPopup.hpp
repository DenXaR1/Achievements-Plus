#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include <unordered_map>
#include "AchievementData.hpp"

class AchievementCard;

enum class StatusFilter {
    All = 0,
    Earned = 1,
    Locked = 2
};

class AchievementsPlusPopup : public geode::Popup {
protected:
    std::vector<AchievementEntry> m_allAchievements;
    std::vector<const AchievementEntry*> m_filtered;
    std::unordered_map<int, AchievementCard*> m_activeCards;

    AchievementCategory m_selectedCategory = AchievementCategory::All;
    StatusFilter m_statusFilter = StatusFilter::All;
    std::string m_searchQuery;

    float m_sidebarScrollOffset = 0.f;
    float m_lastScrollFromTop = -1.f;
    int m_visibleStartIdx = -1;
    int m_visibleEndIdx = -1;

    // Cached layout metrics for the current filtered list
    bool m_curCompact = false;
    bool m_curShowStatProgress = true;
    bool m_curUsePlayerColors = true;
    bool m_curShowCategoryTag = true;
    int m_curCols = 1;
    int m_curTotalRows = 0;
    float m_curCardW = 0.f;
    float m_curCardH = 0.f;
    float m_curPadX = 2.f;
    float m_curPadY = 3.f;
    float m_curGapX = 4.f;
    float m_curGapY = 3.5f;
    float m_curContentH = 0.f;
    float m_curCardScale = 1.f;

    // Popup size depends on the screen, so the panels are computed in init
    float m_popupW = 0.f;
    float m_popupH = 0.f;

    geode::ScrollLayer* m_sidebarScroll = nullptr;
    cocos2d::CCMenu* m_sidebarMenu = nullptr;
    cocos2d::CCMenu* m_filterMenu = nullptr;
    geode::ScrollLayer* m_cardsScroll = nullptr;
    geode::TextInput* m_searchInput = nullptr;
    cocos2d::CCLabelBMFont* m_sectionInfoLabel = nullptr;
    cocos2d::CCLabelBMFont* m_resultCountLabel = nullptr;

    bool init() override;
    void update(float dt) override;
    void buildHeader();
    void buildSidebar();
    void buildContentArea();
    void rebuildSidebarButtons();
    void rebuildFilterPills();
    void applyFilterAndResetScroll();
    void updateVisibleCards(bool force = false);

    void onCategorySelected(cocos2d::CCObject* sender);
    void onFilterSelected(cocos2d::CCObject* sender);
    void onOpenVanilla(cocos2d::CCObject* sender);

public:
    static AchievementsPlusPopup* create();
};
