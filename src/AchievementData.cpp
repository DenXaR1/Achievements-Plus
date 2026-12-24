#include "AchievementData.hpp"

#include <algorithm>
#include <cctype>
#include <map>
#include <unordered_set>

using namespace geode::prelude;

namespace {
    const std::map<std::string, std::pair<std::string, std::string>> kSecretHints = {
        {"geometry.ach.secret04", {"Find the hidden coin on the Coming Soon screen", "Found the hidden coin on the Coming Soon screen"}},
        {"geometry.ach.secret11", {"Destroy this cube on the main menu", "Destroyed this cube on the main menu"}},
        {"geometry.ach.secret12", {"Destroy this cube on the main menu", "Destroyed this cube on the main menu"}},
        {"geometry.ach.secret05", {"Enter 'lenny' into the Vault", "Found the secret ('lenny') in the Vault"}},
        {"geometry.ach.secret06", {"Enter 'sparky' into the Vault", "Stole the Vault Keeper's coin ('sparky')"}},
        {"geometry.ach.secret07", {"Enter 'spooky' into the Vault", "Stole the Vault Keeper's icon ('spooky')"}},
        {"geometry.ach.secret08", {"Enter 'blockbite' into the Vault", "Found the secret ('blockbite') in the Vault"}},
        {"geometry.ach.secret09", {"Enter 'robotop' into the Vault", "Found the secret ('robotop') in the Vault"}},
        {"geometry.ach.secret10", {"Enter 'ahead' into the Vault", "Found the secret ('ahead') in the Vault"}},
        {"geometry.ach.secret13", {"Enter 'mule' into the Vault", "Found the secret ('mule') in the Vault"}},
        {"geometry.ach.secret14", {"Enter 'neverending' into the Vault", "Found the secret ('neverending') in the Vault"}},
        {"geometry.ach.secret15", {"Enter 'gandalfpotter' into the Vault", "Found the secret ('gandalfpotter') in the Vault"}},
        {"geometry.ach.secret16", {"Enter 8, 16, 30, 32, 46, 84 into the Vault", "Entered 8, 16, 30, 32, 46, 84 in the Vault"}},
        {"geometry.ach.secret17", {"Enter your username into the Vault", "Entered your username in the Vault"}},
        {"geometry.ach.secret19", {"Enter 'finalboss' into the Vault", "Found the secret ('finalboss') in the Vault"}},
        {"geometry.ach.v2.secret01", {"Enter 'brainpower' in Vault of Secrets", "Found 'brainpower' in Vault of Secrets"}},
        {"geometry.ach.v2.secret02", {"Solve 'cod3breaker' in Vault of Secrets", "Solved 'cod3breaker' in Vault of Secrets"}},
        {"geometry.ach.v2.secret03", {"Solve 'glubfub' in Vault of Secrets", "Solved 'glubfub' in Vault of Secrets"}},
        {"geometry.ach.v2.secret04", {"Enter 'octocube' in Vault of Secrets", "Found 'octocube' in Vault of Secrets"}},
        {"geometry.ach.v2.secret05", {"Enter your star count in Vault of Secrets", "Entered star count in Vault of Secrets"}},
        {"geometry.ach.v2.secret06", {"Enter 'seven' in Vault of Secrets", "Found 'seven' in Vault of Secrets"}},
        {"geometry.ach.v2.secret07", {"Enter 'gimmiethecolor' in Vault of Secrets", "Found 'gimmiethecolor' in Vault of Secrets"}},
        {"geometry.ach.v2.secret08", {"Enter 'thechickenisonfire' in Vault of Secrets", "Found 'thechickenisonfire' in Vault of Secrets"}},
        {"geometry.ach.v2.secret09", {"Enter 'd4shg30me7ry' in Vault of Secrets", "Found 'd4shg30me7ry' in Vault of Secrets"}},
        {"geometry.ach.v2.secret10", {"Enter 'thechickenisready' in Vault of Secrets", "Found 'thechickenisready' in Vault of Secrets"}},
        {"geometry.ach.v3.secret01", {"Enter 'darkness' in Chamber of Time", "Found 'darkness' in Chamber of Time"}},
        {"geometry.ach.v3.secret02", {"Enter 'silence' in Chamber of Time", "Found 'silence' in Chamber of Time"}},
        {"geometry.ach.v3.secret03", {"Enter 'river' in Chamber of Time", "Found 'river' in Chamber of Time"}},
        {"geometry.ach.v3.secret04", {"Enter 'hunger' in Chamber of Time", "Found 'hunger' in Chamber of Time"}},
        {"geometry.ach.v3.secret05", {"Enter 'volcano' in Chamber of Time", "Found 'volcano' in Chamber of Time"}},
        {"geometry.ach.v3.secret06", {"Enter 'backontrack' in Chamber of Time", "Found 'backontrack' in Chamber of Time"}},
        {"geometry.ach.v3.secret07", {"Enter 'givemehelper' in Chamber of Time", "Found 'givemehelper' in Chamber of Time"}},
        {"geometry.ach.secret01", {"Destroy 1 player on the main menu", "Destroyed 1 player on the main menu"}},
        {"geometry.ach.secret02", {"Destroy 50 players on the main menu", "Destroyed 50 players on the main menu"}},
        {"geometry.ach.secret02b", {"Destroy 100 players on the main menu", "Destroyed 100 players on the main menu"}},
        {"geometry.ach.secret03", {"Destroy 200 players on the main menu", "Destroyed 200 players on the main menu"}},
        {"geometry.ach.secret03b", {"Destroy 500 players on the main menu", "Destroyed 500 players on the main menu"}},
        {"geometry.ach.secret18", {"Destroy 750 players on the main menu", "Destroyed 750 players on the main menu"}},
    };

    bool startsWith(const std::string& str, const std::string& prefix) {
        return str.size() >= prefix.size() && str.compare(0, prefix.size(), prefix) == 0;
    }

    int getBonusShardMin(GameStatsManager* gsm, bool tier2) {
        if (!gsm) return 0;
        if (!tier2) {
            int s = gsm->getStat("16");
            for (const char* k : {"17", "18", "19", "20"}) {
                s = std::min(s, gsm->getStat(k));
            }
            return s;
        } else {
            int s = gsm->getStat("23");
            for (const char* k : {"24", "25", "26", "27"}) {
                s = std::min(s, gsm->getStat(k));
            }
            return s;
        }
    }

    std::string deriveKeyFromID(const std::string& id) {
        static const std::string prefix = "geometry.ach.";
        if (startsWith(id, prefix)) return id.substr(prefix.size());
        return id;
    }
}

namespace achdata {

const std::vector<CategoryMeta>& getCategories() {
    static const std::vector<CategoryMeta> kCategories = {
        {AchievementCategory::All, "All", "GJ_achBtn_001.png"},
        {AchievementCategory::MainLevels, "Main Levels", "GJ_playBtn2_001.png"},
        {AchievementCategory::Tower, "The Tower", "GJ_lock_open_001.png"},
        {AchievementCategory::Spinoffs, "Spinoffs", "GJ_playBtn_001.png"},
        {AchievementCategory::Demons, "Demons", "diffIcon_06_btn_001.png"},
        {AchievementCategory::Insanes, "Insanes", "diffIcon_05_btn_001.png"},
        {AchievementCategory::Online, "Online", "GJ_searchBtn_001.png"},
        {AchievementCategory::Daily, "Daily", "GJ_dailyBtn_001.png"},
        {AchievementCategory::MapPacks, "Map Packs", "GJ_mapPacksBtn_001.png"},
        {AchievementCategory::Gauntlets, "Gauntlets", "GJ_gauntletsBtn_001.png"},
        {AchievementCategory::Lists, "Lists", "GJ_listsBtn_001.png"},
        {AchievementCategory::Stars, "Stars", "GJ_starsIcon_001.png"},
        {AchievementCategory::Moons, "Moons", "GJ_moonsIcon_001.png"},
        {AchievementCategory::SecretCoins, "Secret Coins", "GJ_coinsIcon_001.png"},
        {AchievementCategory::UserCoins, "User Coins", "GJ_coinsIcon2_001.png"},
        {AchievementCategory::Diamonds, "Diamonds", "GJ_diamondsIcon_001.png"},
        {AchievementCategory::Shards1, "Shards I", "fireShardBig_001.png"},
        {AchievementCategory::Shards2, "Shards II", "shard0201ShardBig_001.png"},
        {AchievementCategory::Paths1, "Paths I", "pathIcon_01_001.png"},
        {AchievementCategory::Paths2, "Paths II", "pathIcon_06_001.png"},
        {AchievementCategory::Jumps, "Jumps", "PBtn_Jump_001.png"},
        {AchievementCategory::Attempts, "Attempts", "GJ_statsBtn_001.png"},
        {AchievementCategory::Kills, "Kills", "miniSkull_001.png"},
        {AchievementCategory::Creator, "Creator", "GJ_hammerIcon_001.png"},
        {AchievementCategory::Ratings, "Ratings", "GJ_likesIcon_001.png"},
        {AchievementCategory::Friends, "Friends", "accountBtn_friends_001.png"},
        {AchievementCategory::Secrets, "Secrets", "GJ_lock_001.png"},
        {AchievementCategory::Extras, "Extras", "gj_ytIcon_001.png"},
    };
    return kCategories;
}

AchievementCategory classifyAchievement(const std::string& key, const std::string& id) {
    std::string k = key.empty() ? deriveKeyFromID(id) : key;

    auto any = [&k](std::initializer_list<const char*> prefixes) {
        for (auto p : prefixes) {
            if (startsWith(k, p)) return true;
        }
        return false;
    };
    using C = AchievementCategory;

    if (k == "secret01" || k == "secret02" || k == "secret02b" ||
        k == "secret03" || k == "secret03b" || k == "secret18") return C::Kills;
    // "rateDiff" must be checked before the plain "rate" key below
    if (any({"like", "rateDiff"})) return C::Ratings;
    if (any({"followCreator", "friends"})) return C::Friends;
    if (k == "rate" || k == "mdrate" || any({"moreGames", "facebook", "youtube", "twitter"})) return C::Extras;
    if (any({"subzero", "world", "mdlevel", "mdcoin"})) return C::Spinoffs;
    if (any({"tower"})) return C::Tower;
    if (any({"level", "demoncoin", "special", "steam"})) return C::MainLevels;
    if (any({"demon"})) return C::Demons;
    if (any({"insane"})) return C::Insanes;
    if (any({"custom"})) return C::Online;
    if (any({"daily"})) return C::Daily;
    if (any({"mappacks"})) return C::MapPacks;
    if (any({"gauntlets"})) return C::Gauntlets;
    if (any({"lists"})) return C::Lists;
    if (any({"stars"})) return C::Stars;
    if (any({"moons"})) return C::Moons;
    if (any({"coins"})) return C::SecretCoins;
    if (any({"usercoins"})) return C::UserCoins;
    if (any({"diamonds"})) return C::Diamonds;
    // Tier 1 shards (and their "of each" goals), then tier 2
    if (any({"shardFire", "shardIce", "shardPoison", "shardShadow", "shardLava", "shardBonus0"})) return C::Shards1;
    if (any({"shard"})) return C::Shards2;
    // path01..path05, then path06..path10
    if (any({"path01", "path02", "path03", "path04", "path05"})) return C::Paths1;
    if (any({"path"})) return C::Paths2;
    if (any({"jump"})) return C::Jumps;
    if (any({"attempt"})) return C::Attempts;
    if (any({"creator", "submit", "hyped", "follower"})) return C::Creator;
    return C::Secrets;
}

UnlockType parseUnlockType(const std::string& typeStr) {
    std::string t = toLowerASCII(typeStr);
    if (t == "icon" || t == "cube") return UnlockType::Cube;
    if (t == "color" || t == "color1") return UnlockType::Col1;
    if (t == "color2") return UnlockType::Col2;
    if (t == "ship") return UnlockType::Ship;
    if (t == "ball") return UnlockType::Ball;
    if (t == "bird" || t == "ufo") return UnlockType::Bird;
    if (t == "dart" || t == "wave") return UnlockType::Dart;
    if (t == "robot") return UnlockType::Robot;
    if (t == "spider") return UnlockType::Spider;
    if (t == "swing") return UnlockType::Swing;
    if (t == "jetpack") return UnlockType::Jetpack;
    if (t == "special" || t == "streak" || t == "trail") return UnlockType::Streak;
    if (t == "death") return UnlockType::Death;
    return UnlockType::GJItem;
}

bool isPlayerIconUnlockType(UnlockType type) {
    switch (type) {
        case UnlockType::Cube:
        case UnlockType::Ship:
        case UnlockType::Ball:
        case UnlockType::Bird:
        case UnlockType::Dart:
        case UnlockType::Robot:
        case UnlockType::Spider:
        case UnlockType::Swing:
        case UnlockType::Jetpack:
            return true;
        default:
            return false;
    }
}

std::string getStatKeyForAchievement(const std::string& key, bool& outIsFollowedCreators) {
    outIsFollowedCreators = false;
    if (startsWith(key, "jump")) return "1";
    if (startsWith(key, "attempt")) return "2";
    if (startsWith(key, "custom")) return "4";
    if (startsWith(key, "demon") && !startsWith(key, "demoncoin")) return "5";
    if (startsWith(key, "stars")) return "6";
    if (startsWith(key, "mappacks")) return "7";
    if (startsWith(key, "coins")) return "8";
    if (key == "secret01" || key == "secret02" || key == "secret02b" ||
        key == "secret03" || key == "secret03b" || key == "secret18") return "9";
    if (startsWith(key, "like")) return "10";
    if (startsWith(key, "rateDiff")) return "11";
    if (startsWith(key, "usercoins")) return "12";
    if (startsWith(key, "diamonds")) return "13";
    if (startsWith(key, "daily")) return "15";
    if (startsWith(key, "shardShadow")) return "16";
    if (startsWith(key, "shardPoison")) return "17";
    if (startsWith(key, "shardFire")) return "18";
    if (startsWith(key, "shardIce")) return "19";
    if (startsWith(key, "shardLava")) return "20";
    if (startsWith(key, "shardBonusB")) return "BONUS2";
    if (startsWith(key, "shardBonus")) return "BONUS1";
    if (startsWith(key, "shardEarth")) return "23";
    if (startsWith(key, "shardBlood")) return "24";
    if (startsWith(key, "shardMetal")) return "25";
    if (startsWith(key, "shardLight")) return "26";
    if (startsWith(key, "shardSoul")) return "27";
    if (startsWith(key, "moons")) return "28";
    if (startsWith(key, "gauntlets")) return "40";
    if (startsWith(key, "lists")) return "41";
    if (startsWith(key, "insane")) return "42";
    if (startsWith(key, "followCreator")) {
        outIsFollowedCreators = true;
        return "FOLLOWED";
    }
    if (startsWith(key, "path")) {
        // path01.00 .. path10.10 -> stat 30..39
        if (key.size() >= 6 && std::isdigit(key[4]) && std::isdigit(key[5])) {
            int p = std::stoi(key.substr(4, 2));
            if (p >= 1 && p <= 10) return std::to_string(29 + p);
        }
    }
    return "";
}

int extractTargetNumber(const std::string& text) {
    // First standalone number in the text, thousands separators allowed
    auto isDigit = [&text](size_t i) {
        return i < text.size() && std::isdigit(static_cast<unsigned char>(text[i]));
    };
    for (size_t i = 0; i < text.size(); ++i) {
        if (!isDigit(i) || (i > 0 && std::isalnum(static_cast<unsigned char>(text[i - 1])))) continue;
        int value = 0;
        size_t j = i;
        while (isDigit(j) || (j < text.size() && text[j] == ',' && isDigit(j + 1))) {
            if (text[j] != ',' && value < 100000000) value = value * 10 + (text[j] - '0');
            ++j;
        }
        return value;
    }
    if (text.find(" a ") != std::string::npos || text.find("an ") != std::string::npos || text.find("first") != std::string::npos) {
        return 1;
    }
    return 0;
}

std::string formatWithCommas(int value) {
    bool neg = value < 0;
    std::string s = std::to_string(neg ? -value : value);
    for (int i = static_cast<int>(s.length()) - 3; i > 0; i -= 3) {
        s.insert(i, ",");
    }
    if (neg) s.insert(0, "-");
    return s;
}

std::string toLowerASCII(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

std::vector<AchievementEntry> loadAllAchievements(bool revealSecretHints) {
    std::vector<AchievementEntry> entries;
    std::unordered_set<std::string> seenIDs;

    auto jsonPath = Mod::get()->getResourcesDir() / "achievements.json";
    auto jsonRes = file::readJson(jsonPath);
    if (jsonRes.isOk()) {
        auto root = jsonRes.unwrap();
        if (root.isArray()) {
            for (const auto& item : root) {
                AchievementEntry e;
                e.index = static_cast<int>(item["index"].asInt().unwrapOr(0));
                e.id = item["id"].asString().unwrapOr("");
                e.key = item["key"].asString().unwrapOr(deriveKeyFromID(e.id));
                e.title = item["name"].asString().unwrapOr("Unknown");
                e.achievedDescription = item["achievedDescription"].asString().unwrapOr("");
                e.description = item["description"].asString().unwrapOr(e.achievedDescription);
                e.rewardRaw = item["reward"].asString().unwrapOr("");
                e.rewardTypeStr = item["rewardType"].asString().unwrapOr("");
                e.rewardID = static_cast<int>(item["rewardID"].asInt().unwrapOr(-1));

                if (e.id.empty()) continue;

                e.category = classifyAchievement(e.key, e.id);
                e.isCoinOnly = (e.rewardID <= 0 || e.rewardTypeStr.empty() || e.rewardTypeStr == " ");
                e.unlockType = e.isCoinOnly ? UnlockType::GJItem : parseUnlockType(e.rewardTypeStr);

                auto hintIt = kSecretHints.find(e.id);
                if (hintIt != kSecretHints.end() && (e.category == AchievementCategory::Kills || revealSecretHints)) {
                    e.description = hintIt->second.first;
                    e.achievedDescription = hintIt->second.second;
                }

                e.statKey = getStatKeyForAchievement(e.key, e.isFollowedCreators);
                if (!e.statKey.empty()) {
                    if (startsWith(e.key, "path")) {
                        // pathXX.00 is a plain unlock with no progress; pathXX.01..10 need rank * 100
                        auto dot = e.key.find('.');
                        if (dot != std::string::npos) {
                            int rank = 0;
                            try {
                                rank = std::stoi(e.key.substr(dot + 1));
                            } catch (...) {
                                rank = 0;
                            }
                            e.targetValue = rank > 0 ? rank * 100 : 0;
                        }
                    } else {
                        e.targetValue = extractTargetNumber(e.achievedDescription);
                    }
                }

                seenIDs.insert(e.id);
                entries.push_back(std::move(e));
            }
        }
    } else {
        log::warn("Failed to read resources/achievements.json: {}", jsonRes.unwrapErr());
    }

    // Merge any live achievements present in AchievementManager that aren't in JSON
    auto am = AchievementManager::sharedState();
    if (am && am->m_allAchievements) {
        int nextIdx = static_cast<int>(entries.size()) + 1;
        for (auto obj : CCArrayExt<CCObject*>(am->m_allAchievements)) {
            auto dict = typeinfo_cast<CCDictionary*>(obj);
            if (!dict) continue;

            auto idStr = dict->valueForKey("identifier");
            if (!idStr) continue;
            std::string id = idStr->getCString();
            if (id.empty() || seenIDs.contains(id)) continue;

            AchievementEntry e;
            e.index = nextIdx++;
            e.id = id;
            e.key = deriveKeyFromID(id);
            if (auto t = dict->valueForKey("title")) e.title = t->getCString();
            if (auto d = dict->valueForKey("unachievedDescription")) e.description = d->getCString();
            if (auto ad = dict->valueForKey("achievedDescription")) e.achievedDescription = ad->getCString();
            if (auto ic = dict->valueForKey("icon")) {
                e.rewardRaw = ic->getCString();
                auto pos = e.rewardRaw.find('_');
                if (pos != std::string::npos) {
                    e.rewardTypeStr = e.rewardRaw.substr(0, pos);
                    try {
                        e.rewardID = std::stoi(e.rewardRaw.substr(pos + 1));
                    } catch (...) {
                        e.rewardID = -1;
                    }
                }
            }
            e.isCoinOnly = (e.rewardID <= 0 || e.rewardTypeStr.empty());
            e.unlockType = e.isCoinOnly ? UnlockType::GJItem : parseUnlockType(e.rewardTypeStr);
            e.category = classifyAchievement(e.key, e.id);
            e.statKey = getStatKeyForAchievement(e.key, e.isFollowedCreators);
            if (!e.statKey.empty() && !startsWith(e.key, "path")) {
                e.targetValue = extractTargetNumber(e.achievedDescription);
            }

            seenIDs.insert(e.id);
            entries.push_back(std::move(e));
        }
    }

    for (auto& e : entries) {
        e.searchText = toLowerASCII(e.title + " " + e.description + " " + e.achievedDescription + " " + e.key);
    }

    refreshProgress(entries);
    return entries;
}

void refreshProgress(std::vector<AchievementEntry>& entries) {
    auto am = AchievementManager::sharedState();
    auto gsm = GameStatsManager::sharedState();
    auto glm = GameLevelManager::sharedState();

    for (auto& e : entries) {
        e.isEarned = am ? am->isAchievementEarned(e.id.c_str()) : false;
        e.currentValue = 0;

        if (e.statKey.empty()) continue;

        if (e.isFollowedCreators) {
            e.currentValue = (glm && glm->m_followedCreators)
                ? static_cast<int>(glm->m_followedCreators->count())
                : 0;
        } else if (e.statKey == "BONUS1") {
            e.currentValue = getBonusShardMin(gsm, false);
        } else if (e.statKey == "BONUS2") {
            e.currentValue = getBonusShardMin(gsm, true);
        } else if (gsm) {
            e.currentValue = gsm->getStat(e.statKey.c_str());
        }
    }
}

} // namespace achdata
