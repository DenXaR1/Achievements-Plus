#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/ScrollLayer.hpp>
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
    AchievementCategory m_selectedCategory = AchievementCategory::All;
    StatusFilter m_statusFilter = StatusFilter::All;
    std::string m_searchQuery;

    geode::ScrollLayer* m_sidebarScroll = nullptr;
    geode::ScrollLayer* m_listScroll = nullptr;
    geode::TextInput* m_searchInput = nullptr;
    cocos2d::CCLabelBMFont* m_sectionInfoLabel = nullptr;
    cocos2d::CCMenu* m_filterMenu = nullptr;

    bool init() override;
    void buildHeader();
    void buildSidebar();
    void buildContentArea();
    void rebuildSidebarButtons();
    void rebuildFilterPills();
    void rebuildList();

    void onCategorySelected(cocos2d::CCObject* sender);
    void onFilterSelected(cocos2d::CCObject* sender);
    void onOpenVanilla(cocos2d::CCObject* sender);

public:
    static AchievementsPlusPopup* create();
};
