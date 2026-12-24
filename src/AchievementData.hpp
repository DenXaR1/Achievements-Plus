#pragma once

#include <Geode/Geode.hpp>
#include <string>
#include <vector>

enum class AchievementCategory {
    All,
    MainLevels,
    Tower,
    Spinoffs,
    Demons,
    Insanes,
    Online,
    Daily,
    MapPacks,
    Gauntlets,
    Lists,
    Stars,
    Moons,
    SecretCoins,
    UserCoins,
    Diamonds,
    Shards1,
    Shards2,
    Paths1,
    Paths2,
    Jumps,
    Attempts,
    Kills,
    Creator,
    Ratings,
    Friends,
    Secrets,
    Extras
};

struct CategoryMeta {
    AchievementCategory id;
    std::string name;
    std::string iconFrame;
};

struct AchievementEntry {
    int index = 0;
    std::string id;
    std::string key;
    std::string title;
    std::string description;
    std::string achievedDescription;
    std::string searchText; // lowercased once so typing in the search box stays fast
    std::string rewardRaw;
    std::string rewardTypeStr;
    UnlockType unlockType = UnlockType::GJItem;
    int rewardID = -1;
    AchievementCategory category = AchievementCategory::SecretsVaults;
    std::string statKey;
    int targetValue = 0;
    bool isCoinOnly = false;
    bool isFollowedCreators = false;
    bool isEarned = false;
    int currentValue = 0;
};

namespace achdata {
    const std::vector<CategoryMeta>& getCategories();
    AchievementCategory classifyAchievement(const std::string& key, const std::string& id);
    UnlockType parseUnlockType(const std::string& typeStr);
    std::string getStatKeyForAchievement(const std::string& key, bool& outIsFollowedCreators);
    int extractTargetNumber(const std::string& text);
    std::string formatWithCommas(int value);
    std::string toLowerASCII(std::string s);
    bool isPlayerIconUnlockType(UnlockType type);

    std::vector<AchievementEntry> loadAllAchievements(bool revealSecretHints);
    void refreshProgress(std::vector<AchievementEntry>& entries);
}
