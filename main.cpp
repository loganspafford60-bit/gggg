#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/string.hpp>
#include <arcticwoof.currency-reward-api/API.hpp>
#include <map>
#include <vector>

using namespace geode::prelude;

struct Reward { int id; int amount; };

static std::vector<Reward> parseRewards(std::string const& s) {
    std::vector<Reward> out;
    size_t i = 0;
    while (i < s.size()) {
        size_t e = s.find(',', i);
        if (e == std::string::npos) e = s.size();
        auto part = s.substr(i, e - i);
        auto eq = part.find_first_of("=:");
        if (eq != std::string::npos) {
            auto id = numFromString<int>(part.substr(0, eq));
            auto am = numFromString<int>(part.substr(eq + 1));
            if (id && am && *am > 0) out.push_back({*id, *am});
        }
        i = e + 1;
    }
    return out;
}

static char const* statKey(int id) {
    switch (id) {
        case 1: return "18"; case 2: return "19"; case 3: return "17";
        case 4: return "16"; case 5: return "20"; case 6: return "21";
        case 7: return "14"; case 8: return "13"; case 10: return "23";
        case 11: return "24"; case 12: return "25"; case 13: return "26";
        case 14: return "27"; case 15: return "43";
    }
    return nullptr;
}

static char const* spriteFor(int id) {
    switch (id) {
        case 1: return "fireShardSmall_001.png";
        case 2: return "iceShardSmall_001.png";
        case 3: return "poisonShardSmall_001.png";
        case 4: return "shadowShardSmall_001.png";
        case 5: return "lavaShardSmall_001.png";
        case 6: return "GJ_bigKey_001.png";
        case 7: return "currencyOrbIcon_001.png";
        case 8: return "currencyDiamondIcon_001.png";
        case 10: return "shard0201ShardSmall_001.png";
        case 11: return "shard0202ShardSmall_001.png";
        case 12: return "shard0203ShardSmall_001.png";
        case 13: return "shard0204ShardSmall_001.png";
        case 14: return "shard0205ShardSmall_001.png";
        case 15: return "GJ_bigGoldKey_001.png";
    }
    return nullptr;
}

class $modify(DuskyPL, PlayLayer) {
    struct Fields {
        std::vector<Reward> rewards;
        bool fetched = false;
        bool granted = false;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        int lid = level->m_levelID.value();
        if (lid > 0) {
            auto url = fmt::format("{}?levelID={}", Mod::get()->getSettingValue<std::string>("url"), lid);
            Ref<DuskyPL> self = this;
            async::spawn(web::WebRequest().get(url), [self](web::WebResponse res) {
                if (!res.ok()) return;
                auto str = res.string().unwrapOr("");
                self->m_fields->rewards = parseRewards(str);
                self->m_fields->fetched = true;
            });
        }
        return true;
    }

    void giveIcon(int id, int idx) {
        auto gm = GameManager::get();
        int t = id - 1000;
        if (t >= 2 && t <= 3) gm->unlockColor(idx, static_cast<UnlockType>(t));
        else gm->unlockIcon(idx, gm->unlockTypeToIconType(t));
    }

    void levelComplete() {
        auto f = m_fields.self();
        bool real = !m_isTestMode && !m_isPracticeMode && m_level->m_levelID.value() > 0;
        if (real && f->fetched && !f->granted) {
            f->granted = true;
            auto gsm = GameStatsManager::sharedState();
            arcticwoof::currency::clearAllPendingCurrency();
            for (auto& r : f->rewards) {
                if (auto k = statKey(r.id)) {
                    gsm->incrementStat(k, r.amount);
                    if (auto sp = spriteFor(r.id)) {
                        auto icon = CCSprite::createWithSpriteFrameName(sp);
                        if (icon) arcticwoof::currency::appendCurrency(icon, nullptr, 0, r.amount, false, {255, 255, 255}, false);
                    }
                } else if (r.id >= 1001 && r.id <= 1015) {
                    giveIcon(r.id, r.amount);
                    auto icon = GJItemIcon::createBrowserItem(static_cast<UnlockType>(r.id - 1000), r.amount);
                    if (icon) {
                        icon->setScale(0.6f);
                        arcticwoof::currency::appendCurrency(icon, nullptr, 0, 1, false, {255, 255, 255}, true);
                    }
                }
            }
            GameManager::get()->save();
        }
        PlayLayer::levelComplete();
    }
};
