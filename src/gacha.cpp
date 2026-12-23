#include "gacha.h"

namespace gacha {
namespace {
// 이름은 가칭. 일반 1~12 는 시안(docs/art/mossling-types-concept.png), 13~20 과 희귀 이상은 외형 대기
const char* const kKo[kSpecies] = {
    "새싹", "단풍", "서리", "벚꽃", "버섯", "도토리", "고양이", "토끼", "꿀벌", "물방울",
    "밤하늘", "왕관", "클로버", "해바라기", "솔방울", "깃털", "체리", "민들레", "선인장", "달팽이",
    "이끼거북", "구름양", "이슬여우", "두더지", "버들부엉이", "연잎개구리", "솜털햄스터", "잎새", "호박벌", "수정달팽이",
    "숲의 사슴", "무지개고래", "달토끼", "불씨여우", "고목 정령",
    "반딧불", "눈송이", "행운", "정원사", "무지개",
};
const char* const kEn[kSpecies] = {
    "Sprout", "Maple", "Frost", "Blossom", "Mushroom", "Acorn", "Kitty", "Bunny", "Bee", "Droplet",
    "Night sky", "Crown", "Clover", "Sunflower", "Pinecone", "Feather", "Cherry", "Dandelion", "Cactus", "Snail",
    "Moss turtle", "Cloud sheep", "Dew fox", "Mole", "Willow owl", "Lily frog", "Fluff hamster", "Leaflet", "Bumblebee", "Crystal snail",
    "Forest deer", "Rainbow whale", "Moon rabbit", "Ember fox", "Old-tree spirit",
    "Firefly", "Snowflake", "Lucky", "Gardener", "Rainbow",
};
const char* const kHintKo[kHidden] = {
    "깊은 밤에 찾아온다", "눈 내린 정원을 좋아한다", "7이 셋 모이면", "정원이 장식으로 가득할 때", "일반 모스링을 모두 만나면",
};
const char* const kHintEn[kHidden] = {
    "Visits deep at night", "Loves a snowy garden", "When three 7s line up", "When the garden is full of decor",
    "After meeting every common mossling",
};
// 생김새(moss_styles.h): 일반 1~12번은 자기 그림, 나머지는 몸 색만 빌린다 (0 초록 · 1 가을 · 2 서리 · 3 벚꽃)
const int8_t kVariant[kSpecies] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0, 1, 1, 3, 3, 0, 2, 2,
    0, 2, 2, 1, 0, 0, 3, 0, 1, 2,
    0, 2, 3, 1, 0,
    0, 2, 1, 0, 3,
};

uint32_t next(uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}
int pick(uint32_t& s, int n) { return static_cast<int>(next(s) % static_cast<uint32_t>(n)); }
} // namespace

Tier tier_of(int sp) {
    if (sp < kFirstRare) return Common;
    if (sp < kFirstLegend) return Rare;
    if (sp < kFirstHidden) return Legend;
    return Hidden;
}

const char* name(int sp, bool ko) { return (sp < 0 || sp >= kSpecies) ? "" : (ko ? kKo[sp] : kEn[sp]); }
const char* hidden_hint(int i, bool ko) { return (i < 0 || i >= kHidden) ? "" : (ko ? kHintKo[i] : kHintEn[i]); }
int moss_variant(int sp) { return (sp < 0 || sp >= kSpecies) ? 0 : kVariant[sp]; }

int Collection::owned_in(Tier t) const {
    int n = 0;
    for (int sp = 0; sp < kSpecies; ++sp)
        if (stars[sp] && tier_of(sp) == t) ++n;
    return n;
}

bool hidden_condition(int i, const Collection& c, const Context& ctx) {
    switch (i) {
    case 0: return ctx.hour >= 2 && ctx.hour < 4;              // 반딧불: 새벽 2~4시
    case 1: return ctx.theme == 3;                             // 눈송이: 겨울 눈 테마
    case 2: return ctx.dewAfter >= 0 && ctx.dewAfter % 1000 == 777; // 행운: 뽑고 남은 이슬 끝 세 자리 777
    case 3: return ctx.allDecorPlaced;                         // 정원사: 장식 8종 모두 배치
    case 4: return c.owned_in(Common) == kCommon;              // 무지개: 일반 20종 모두
    default: return false;
    }
}

Result roll(Collection& c, const Context& ctx) {
    int sp = -1;
    for (int i = 0; i < kHidden && sp < 0; ++i)
        if (!c.owns(kFirstHidden + i) && hidden_condition(i, c, ctx)) sp = kFirstHidden + i;
    if (sp < 0) {
        int r = pick(c.rng, 100);
        const bool sure = c.sinceRare >= (ctx.pity < 1 ? 1 : ctx.pity) || ctx.minTier >= Rare;
        if (sure) r = pick(c.rng, kRarePct + kLegendPct) + kCommonPct; // 확정: 희귀·전설만
        if (ctx.minTier >= Legend) r = kCommonPct + kRarePct;          // 전설 씨앗
        if (r < kCommonPct) sp = pick(c.rng, kCommon);
        else if (r < kCommonPct + kRarePct) sp = kFirstRare + pick(c.rng, kRare);
        else sp = kFirstLegend + pick(c.rng, kLegend);
    }
    c.sinceRare = tier_of(sp) == Common ? c.sinceRare + 1 : 0;

    Result res;
    res.species = sp;
    res.isNew = c.stars[sp] == 0;
    if (!res.isNew) res.stardust = kDustPerDupe[tier_of(sp)] * (c.stars[sp] >= kMaxStars ? 2 : 1);
    if (c.stars[sp] < kMaxStars) ++c.stars[sp];
    res.stars = c.stars[sp];
    return res;
}

double garden_bonus(const int* species, int n) {
    double b = 0;
    for (int i = 0; i < n; ++i)
        if (species[i] >= 0 && species[i] < kSpecies) b += kGardenTierBonus[tier_of(species[i])];
    return b;
}

double dex_bonus(const Collection& c) {
    int owned = 0, full = 0;
    for (int sp = 0; sp < kSpecies; ++sp) {
        owned += c.stars[sp] > 0;
        full += c.stars[sp] >= kMaxStars;
    }
    return 0.005 * (owned + full);
}
} // namespace gacha
