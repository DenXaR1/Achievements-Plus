#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>
#include "AchievementData.hpp"

enum class StatusFilter {
    All = 0,
    Earned = 1,
    Locked = 2
};

class AchievementsPlusPopup : public geode::Popup {
protected:
    std::vector<AchievementEntry> m_allAchievements;
    std::vector<const AchievementEntry*> m_filtered;

    AchievementCategory m_selectedCategory = AchievementCategory::All;
    StatusFilter m_statusFilter = StatusFilter::All;
    std::string m_searchQuery;
    int m_currentPage = 0;
    int m_totalPages = 1;

    cocos2d::CCMenu* m_sidebarMenu = nullptr;
    cocos2d::CCMenu* m_filterMenu = nullptr;
    cocos2d::CCNode* m_cardsContainer = nullptr;
    geode::TextInput* m_searchInput = nullptr;
    cocos2d::CCLabelBMFont* m_sectionInfoLabel = nullptr;
    cocos2d::CCLabelBMFont* m_pageLabel = nullptr;
    CCMenuItemSpriteExtra* m_prevBtn = nullptr;
    CCMenuItemSpriteExtra* m_nextBtn = nullptr;

    bool init() override;
    void buildHeader();
    void buildSidebar();
    void buildContentArea();
    void rebuildSidebarButtons();
    void rebuildFilterPills();
    void applyFilterAndResetPage();
    void renderCurrentPage();

    void onCategorySelected(cocos2d::CCObject* sender);
    void onFilterSelected(cocos2d::CCObject* sender);
    void onPrevPage(cocos2d::CCObject* sender);
    void onNextPage(cocos2d::CCObject* sender);
    void onOpenVanilla(cocos2d::CCObject* sender);

public:
    static AchievementsPlusPopup* create();
};
