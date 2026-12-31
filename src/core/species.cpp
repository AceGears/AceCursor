#include "rig.h"
namespace ace {
static Color H(uint32_t v) { return Color::hex(v); }
const std::vector<Species>& allSpecies() {
    static const std::vector<Species> all = [] {
        std::vector<Species> v;
        auto cat = [&](const char* id, const char* name, const char* per, uint32_t fur, uint32_t belly, uint32_t dark,
                       uint32_t stripe, uint32_t patch, uint32_t ear, uint32_t nose, uint32_t eye, uint32_t line, Pattern p) -> Species& {
            Species s{id, name, per, H(fur), H(belly), H(dark), H(stripe), H(patch), H(ear), H(nose), H(eye), H(line), p};
            v.push_back(s); return v.back();
        };
        // The anime cats share one set of drawn frames; each is a recolor of the fur.
        auto anime = [&](const char* id, const char* name, const char* per, float hue, float sat, float val, uint32_t line) {
            Species s{id, name, per, H(0xF2A04B), H(0xFFF1DC), H(0xD07A2C), H(0xC9651F), H(0xFFFFFF), H(0xF7B7A3), H(0xE98F8A), H(0x4CAF50), H(line), Pattern::Tabby};
            s.sprite = true; s.coatHue = hue; s.coatSat = sat; s.coatVal = val; v.push_back(s);
        };
        anime("anime-mikan", "Mikan", "Orange tabby. Bright, curious, always nearby", 0, 1, 1, 0x5A2E12);
        anime("anime-gin", "Gin", "Silver tabby. Cool-headed and watchful", 0, .07f, 1.0f, 0x35353C);
        anime("anime-kinako", "Kinako", "Cream tabby. Soft, sleepy, fond of sunbeams", .01f, .5f, 1.1f, 0x6B4A2A);
        anime("anime-kuri", "Kuri", "Chestnut tabby. Steady and a little stubborn", -.015f, .78f, .62f, 0x3A2212);
        anime("anime-sumi", "Sumi", "Smoke tabby. Quiet as ink, quick as a shadow", 0, .1f, .42f, 0x1C1C22);
        cat("orange-tabby", "Orange Tabby", "Sunny, bold, first to the food bowl", 0xF2A04B, 0xFFF1DC, 0xD07A2C, 0xC9651F, 0xFFFFFF, 0xF7B7A3, 0xE88A84, 0x7CB342, 0x4A2A17, Pattern::Tabby);
        cat("black", "Black Cat", "Quiet, watchful, sudden", 0x34323D, 0x45424F, 0x1F1D26, 0x24222B, 0xFFFFFF, 0x7A5C6E, 0x5C4A57, 0xF4C430, 0x0E0D12, Pattern::Solid);
        cat("white", "White Cat", "Poised and a little vain", 0xFAF7F2, 0xFFFFFF, 0xD9D2CB, 0xE4DDD6, 0xFFFFFF, 0xF6BFC0, 0xF0989C, 0x5AA9E6, 0x5B5058, Pattern::Solid).fluff = .3f;
        cat("calico", "Calico", "Opinionated in three colors", 0xFFFAF2, 0xFFFFFF, 0xDCD0C2, 0x3B3336, 0xE8923F, 0xF6BFB4, 0xEE9A98, 0xA2B84A, 0x4A3A35, Pattern::Calico);
        { auto& s = cat("siamese", "Siamese", "Talkative and very attached", 0xF3E6D3, 0xFBF3E6, 0xCDB499, 0x5A4238, 0x5A4238, 0x8A6A62, 0x4C3832, 0x4FA8F0, 0x3A2A25, Pattern::Pointed); s.cheeks = .72f; s.bodyFat = .88f; s.legLen = 1.12f; s.ears = Ear::Large; s.headSize = .95f; }
        cat("tuxedo", "Tuxedo Cat", "Always overdressed", 0x33333E, 0xFDFBF7, 0x1E1E27, 0x26262F, 0xFFFFFF, 0xE3A9A8, 0xE59B9B, 0x9CCB5A, 0x111017, Pattern::Tuxedo);
        cat("gray-tabby", "Gray Tabby", "Patient hunter of lint", 0xA3A7AE, 0xEDEDEB, 0x7A7E87, 0x5F636D, 0xFFFFFF, 0xE8B5AF, 0xD48C88, 0xD9A441, 0x33343C, Pattern::Tabby);
        { auto& s = cat("british-shorthair", "British Shorthair", "Unhurried and round on purpose", 0x8492A6, 0x98A5B7, 0x66738A, 0x717E94, 0xFFFFFF, 0xB79AA6, 0x5F6678, 0xEE9A2E, 0x2D3340, Pattern::Solid); s.cheeks = 1.35f; s.bodyFat = 1.14f; s.legLen = .88f; s.headSize = 1.08f; s.energy = .75f; }
        { auto& s = cat("scottish-fold", "Scottish Fold", "Sweet, solemn, owl-eyed", 0xC9B49A, 0xF7EEE0, 0xA38C70, 0x8F7759, 0xFFFFFF, 0xEDBFB0, 0xD98E86, 0xE2A13A, 0x463829, Pattern::Tabby); s.ears = Ear::Folded; s.cheeks = 1.28f; s.eyeSize = 1.14f; s.headSize = 1.05f; s.energy = .8f; }
        { auto& s = cat("ragdoll", "Ragdoll", "Goes limp when hugged", 0xF6EEE4, 0xFFFFFF, 0xD3C4B5, 0x8B7468, 0x8B7468, 0xE9B9B4, 0xE59F9E, 0x4B9BEA, 0x4B3D3A, Pattern::Pointed); s.tail = Tail::Plush; s.fluff = 1; s.cheeks = 1.2f; s.bodyFat = 1.08f; s.energy = .8f; }
        { auto& s = cat("ginger-kitten", "Ginger Kitten", "All paws, no plan", 0xF8B568, 0xFFF6E8, 0xDB8B3C, 0xDD7E30, 0xFFFFFF, 0xF9C1B0, 0xEF938E, 0x4DB6AC, 0x573018, Pattern::Tabby); s.headSize = 1.16f; s.bodyLen = .8f; s.bodyFat = .86f; s.legLen = .82f; s.eyeSize = 1.2f; s.energy = 1.5f; }
        { auto& s = cat("midnight-neon", "Midnight Neon Cat", "Runs on static electricity", 0x1C1638, 0x2A1F55, 0x100B24, 0x29F0FF, 0xFF3DBB, 0xFF3DBB, 0xFF6FD0, 0x5DFFE6, 0x29E6FF, Pattern::Neon); s.energy = 1.2f; }

        auto other = [&](const char* id, const char* name, const char* per, uint32_t fur, uint32_t belly, uint32_t dark, uint32_t stripe,
                         uint32_t patch, uint32_t ear, uint32_t nose, uint32_t eye, uint32_t line, Pattern p, Ear e, Tail t) -> Species& {
            Species& s = cat(id, name, per, fur, belly, dark, stripe, patch, ear, nose, eye, line, p);
            s.ears = e; s.tail = t; s.isCat = false; return s;
        };
        { auto& s = other("puppy", "Puppy", "Thrilled that you moved the mouse", 0xD9A871, 0xFFF4E4, 0xB07F4A, 0x8A5A34, 0x8A5A34, 0x8A5A34, 0x3A2A28, 0x4A2F22, 0x40291B, Pattern::Bicolor, Ear::Floppy, Tail::Slim); s.snout = .8f; s.energy = 1.5f; }
        { auto& s = other("corgi", "Corgi", "Short legs, long ambitions", 0xEBA257, 0xFFFFFF, 0xC47C35, 0xC47C35, 0xFFFFFF, 0xF3C0AE, 0x2E2526, 0x3D261A, 0x4A2B17, Pattern::Bicolor, Ear::Large, Tail::Stub); s.snout = .8f; s.legLen = .66f; s.bodyLen = 1.16f; s.bodyFat = 1.08f; s.energy = 1.3f; }
        { auto& s = other("shiba-inu", "Shiba Inu", "Dignified until there is a leaf", 0xE39A4F, 0xFFF3E1, 0xBC7631, 0xBC7631, 0xFFF3E1, 0xF6D2BD, 0x2B2224, 0x35211A, 0x47290F, Pattern::Mask, Ear::Pointed, Tail::Curled); s.snout = .75f; s.cheeks = 1.2f; }
        { auto& s = other("fox", "Fox", "Has already thought of that", 0xEC7B34, 0xFFF6EC, 0xC45A1D, 0x3A2A2C, 0xFFFFFF, 0x3A2A2C, 0x2B2021, 0xC98A1B, 0x46210F, Pattern::Mask, Ear::Large, Tail::Bushy); s.snout = 1.05f; s.cheeks = 1.05f; s.bodyFat = .9f; }
        { auto& s = other("red-panda", "Red Panda", "Stands up to look bigger", 0xC8552B, 0x3A2320, 0x94381A, 0x7E2F17, 0xFFF2E2, 0xFFF2E2, 0x2A1A1A, 0x3A221C, 0x38160C, Pattern::RedPanda, Ear::Round, Tail::Bushy); s.snout = .45f; s.cheeks = 1.3f; s.bodyFat = 1.06f; s.energy = .9f; }
        { auto& s = other("rabbit", "Rabbit", "Mostly ears and worry", 0xCDBBAA, 0xFFFAF3, 0xA89582, 0xA89582, 0xFFFFFF, 0xF2B9B4, 0xE4918F, 0x4B2E2A, 0x4A3B33, Pattern::Solid, Ear::Long, Tail::Stub); s.bodyLen = .85f; s.legLen = .8f; s.bodyFat = 1.05f; s.cheeks = 1.1f; s.energy = 1.2f; }
        { auto& s = other("hamster", "Hamster", "Storing something in there", 0xE9BE84, 0xFFFBF3, 0xC79655, 0xC79655, 0xFFFFFF, 0xF3B9AC, 0xE98F8A, 0x241A1C, 0x54391F, Pattern::Bicolor, Ear::Round, Tail::Stub); s.bodyLen = .66f; s.legLen = .5f; s.bodyFat = 1.18f; s.headSize = 1.02f; s.cheeks = 1.5f; s.eyeSize = .86f; s.energy = 1.4f; }
        return v;
    }();
    return all;
}
int speciesIndex(const std::string& id) {
    auto& v = allSpecies();
    for (size_t i = 0; i < v.size(); i++) if (id == v[i].id) return (int)i;
    return 0;
}
}  // namespace ace
