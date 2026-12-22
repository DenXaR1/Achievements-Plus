#pragma once

#include <Geode/Geode.hpp>
#include "AchievementData.hpp"

class AchievementCard : public cocos2d::CCNode {
protected:
    AchievementEntry m_entry;
    bool init(
        const AchievementEntry& entry,
        float width,
        float height,
        bool compact,
        bool showCategoryTag,
        bool showStatProgress,
        bool usePlayerColors,
        cocos2d::CCNode* clipNode
    );
    void onIconClicked(cocos2d::CCObject* sender);

public:
    static AchievementCard* create(
        const AchievementEntry& entry,
        float width,
        float height,
        bool compact,
        bool showCategoryTag,
        bool showStatProgress,
        bool usePlayerColors,
        cocos2d::CCNode* clipNode = nullptr
    );
};
