#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include "AchievementsPlusPopup.hpp"

using namespace geode::prelude;

class $modify(AchievementsPlusMenuLayer, MenuLayer) {
    void onAchievements(CCObject* sender) {
        if (!Mod::get()->getSettingValue<bool>("replace-vanilla")) {
            MenuLayer::onAchievements(sender);
            return;
        }

        if (auto popup = AchievementsPlusPopup::create()) {
            popup->m_noElasticity = GameManager::get()->getGameVariable("0168");
            popup->show();
        } else {
            MenuLayer::onAchievements(sender);
        }
    }
};
