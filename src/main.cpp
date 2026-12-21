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

    int g_selectedTab = static_cast<int>(AchievementTab::All);

    constexpr std::array<char const*, 6> TAB_LABELS = {
        "ALL", "LEVELS", "STARS", "COINS", "GENERAL", "OTHER"
    };

    std::string lowercase(std::string value) {
        std::transform(value.begin(), value.end(), value.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return value;
    }

    bool containsAny(std::string const& value, std::initializer_list<char const*> needles) {
        for (auto needle : needles) {
            if (value.find(needle) != std::string::npos) return true;
        }
        return false;
    }

    int categoryForAchievementID(std::string id) {
        id = lowercase(std::move(id));

        if (id.find("coin") != std::string::npos) {
            return static_cast<int>(AchievementTab::Coins);
        }

        if (containsAny(id, {"level", "demon", "gauntlet", "mappack", "map-pack"})) {
            return static_cast<int>(AchievementTab::Levels);
        }

        if (containsAny(id, {"star", "moon", "shard", "orb", "diamond"})) {
            return static_cast<int>(AchievementTab::Stars);
        }

        if (containsAny(id, {
            "attempt", "jump", "friend", "follow", "like", "rate",
            "creator", "submit", "comment", "profile", "icon",
            "daily", "weekly", "quest", "chest", "steam", "youtube",
            "facebook", "twitter"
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
            auto achievement = typeinfo_cast<cocos2d::CCDictionary*>(object);
            auto idString = achievement
                ? typeinfo_cast<cocos2d::CCString*>(achievement->objectForKey("identifier"))
                : nullptr;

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

    // The original list must be restored even if the native page builder exits early.
    struct AchievementListRestore {
        AchievementManager* manager;
        cocos2d::CCArray* originalList;

        ~AchievementListRestore() {
            manager->m_allAchievementsSorted = originalList;
        }
    };
}

class $modify(TabbedAchievementsLayer, AchievementsLayer) {
    void customSetup() {
        AchievementsLayer::customSetup();

        g_selectedTab = static_cast<int>(AchievementTab::All);

        auto winSize = cocos2d::CCDirector::sharedDirector()->getWinSize();
        auto tabMenu = cocos2d::CCMenu::create();
        if (!tabMenu) return;

        float usableWidth = winSize.width * 0.9f;
        float step = usableWidth / static_cast<float>(TAB_LABELS.size());

        for (int i = 0; i < static_cast<int>(TAB_LABELS.size()); ++i) {
            auto label = cocos2d::CCLabelBMFont::create(TAB_LABELS[i], "bigFont.fnt");
            if (!label) continue;

            auto labelWidth = label->getContentSize().width;
            auto scale = labelWidth > 0.f
                ? std::min(0.42f, step * 0.8f / labelWidth)
                : 0.42f;
            label->setScale(scale);
            auto button = CCMenuItemSpriteExtra::create(
                label, this, menu_selector(TabbedAchievementsLayer::onAchievementTab)
            );
            if (!button) continue;

            button->setTag(i);
            button->setScale(i == static_cast<int>(AchievementTab::All) ? 1.12f : 1.f);
            button->setColor(i == static_cast<int>(AchievementTab::All)
                ? cocos2d::ccColor3B{255, 220, 80}
                : cocos2d::ccColor3B{255, 255, 255});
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

        g_selectedTab = std::clamp(
            item->getTag(),
            0,
            static_cast<int>(TAB_LABELS.size()) - 1
        );
        if (auto menu = item->getParent()) {
            auto children = menu->getChildren();
            if (children) {
                for (unsigned int i = 0; i < children->count(); ++i) {
                    auto button = typeinfo_cast<CCMenuItemSpriteExtra*>(children->objectAtIndex(i));
                    if (button) {
                        button->setScale(button == item ? 1.12f : 1.f);
                        button->setColor(button == item
                            ? cocos2d::ccColor3B{255, 220, 80}
                            : cocos2d::ccColor3B{255, 255, 255});
                    }
                }
            }
        }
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

        auto filteredList = makeFilteredArray(originalList, g_selectedTab);
        AchievementListRestore restore{manager, originalList};
        manager->m_allAchievementsSorted = filteredList;
        AchievementsLayer::loadPage(page);
    }
};
