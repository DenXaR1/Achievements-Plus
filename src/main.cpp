#include <Geode/Geode.hpp>
#include <Geode/modify/AchievementsLayer.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <string>

using namespace geode::prelude;

namespace {
    enum class AchievementTab : int {
        All = 0,
        Levels,
        Stars,
        Coins,
        General,
        Other
    };

    // The game uses one global achievements layer at a time.
    int g_selectedTab = static_cast<int>(AchievementTab::All);

    constexpr std::array<char const*, 6> TAB_LABELS = {
        "ALL", "LEVELS", "STARS", "COINS", "GENERAL", "OTHER"
    };

    std::string lower(std::string value) {
        std::transform(value.begin(), value.end(), value.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return value;
    }

    bool containsAny(std::string const& value,
                     std::initializer_list<char const*> needles) {
        for (auto needle : needles) {
            if (value.find(needle) != std::string::npos) return true;
        }
        return false;
    }

    int categoryForAchievementID(std::string id) {
        id = lower(std::move(id));

        // Main-level completion achievements (normal/practice).
        if (id.find("level") != std::string::npos ||
            id.find("demon") != std::string::npos ||
            id.find("gauntlet") != std::string::npos ||
            id.find("map-pack") != std::string::npos) {
            return static_cast<int>(AchievementTab::Levels);
        }

        // Collectibles and currency-related achievements.
        if (containsAny(id, {"coin", "star", "moon", "shard", "orb", "diamond"})) {
            // Secret/user coins are kept in the Coins tab.
            if (containsAny(id, {"coin"}))
                return static_cast<int>(AchievementTab::Coins);
            return static_cast<int>(AchievementTab::Stars);
        }

        // General play, creator and social milestones.
        if (containsAny(id, {
            "attempt", "jump", "friend", "follow", "like", "rate",
            "creator", "submit", "comment", "profile", "icon",
            "daily", "weekly", "quest", "chest", " demon"
        })) {
            return static_cast<int>(AchievementTab::General);
        }

        return static_cast<int>(AchievementTab::Other);
    }

    cocos2d::CCArray* makeFilteredArray(cocos2d::CCArray* source, int tab) {
        auto result = cocos2d::CCArray::create();
        if (!source) return result;

        for (unsigned int i = 0; i < source->count(); ++i) {
            auto object = source->objectAtIndex(i);
            auto idString = typeinfo_cast<cocos2d::CCString*>(object);

            // Keep unknown object types visible in All and Other rather than
            // accidentally hiding achievements if a game update changes data.
            if (!idString) {
                if (tab == static_cast<int>(AchievementTab::All) ||
                    tab == static_cast<int>(AchievementTab::Other)) {
                    result->addObject(object);
                }
                continue;
            }

            if (tab == static_cast<int>(AchievementTab::All) ||
                categoryForAchievementID(idString->getCString()) == tab) {
                result->addObject(object);
            }
        }
        return result;
    }
}

class $modify(TabbedAchievementsLayer, AchievementsLayer) {
    void customSetup() {
        AchievementsLayer::customSetup();

        g_selectedTab = static_cast<int>(AchievementTab::All);

        auto winSize = cocos2d::CCDirector::sharedDirector()->getWinSize();
        auto tabMenu = cocos2d::CCMenu::create();
        if (!tabMenu) return;

        // A compact single-row layout adapts to both phone and desktop widths.
        float usableWidth = winSize.width * 0.86f;
        float step = usableWidth / static_cast<float>(TAB_LABELS.size());

        for (int i = 0; i < static_cast<int>(TAB_LABELS.size()); ++i) {
            auto label = cocos2d::CCLabelBMFont::create(TAB_LABELS[i], "bigFont.fnt");
            if (!label) continue;

            label->setScale(0.42f);
            if (i == g_selectedTab) {
                label->setColor({255, 220, 80});
            }

            auto button = CCMenuItemSpriteExtra::create(
                label, this, menu_selector(TabbedAchievementsLayer::onAchievementTab)
            );
            if (!button) continue;

            button->setTag(i);
            float x = -usableWidth / 2.f + step * (static_cast<float>(i) + 0.5f);
            button->setPosition({x, 0.f});
            tabMenu->addChild(button);
        }

        tabMenu->setPosition({
            winSize.width / 2.f,
            winSize.height / 2.f + 62.f
        });
        m_mainLayer->addChild(tabMenu, 100);
    }

    void onAchievementTab(cocos2d::CCObject* sender) {
        auto item = typeinfo_cast<cocos2d::CCNode*>(sender);
        if (!item) return;

        g_selectedTab = std::clamp(item->getTag(), 0, 5);
        loadPage(0);
    }

    void loadPage(int page) {
        auto manager = AchievementManager::sharedState();
        if (!manager) {
            AchievementsLayer::loadPage(page);
            return;
        }

        auto originalList = manager->m_allAchievementsSorted;
        if (!originalList || g_selectedTab == static_cast<int>(AchievementTab::All)) {
            AchievementsLayer::loadPage(page);
            return;
        }

        // loadPage reads this manager array to construct the native AchievementCell
        // list. Swap it only for the duration of the original call; the saved game,
        // unlock state and achievement definitions are never modified.
        auto filteredList = makeFilteredArray(originalList, g_selectedTab);
        manager->m_allAchievementsSorted = filteredList;
        AchievementsLayer::loadPage(page);
        manager->m_allAchievementsSorted = originalList;
    }
};
