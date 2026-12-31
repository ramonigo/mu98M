#pragma once
// Existing MU98M charset byte: base class in bits 5..7, evolution in 3..4.
// No packet sizes or server encodings are changed.
namespace ClassEvolution {
constexpr unsigned char DecodePacked(unsigned char packed) {
    const int base = (packed >> 5) & 7;
    const int tier = (packed & 0x18) == 0x18 ? 2 : (packed & 0x10 ? 1 : 0);
    return static_cast<unsigned char>(base | (tier << 3));
}
constexpr int VisualTier(int klass) {
    return (klass & 7) == 3 ? 0 : ((klass >> 3) != 0 ? 1 : 0);
}
constexpr int ModelIndex(int klass) { return (klass & 7) + 4 * VisualTier(klass); }
constexpr bool Third(int klass) { return (klass >> 3) == 2; }
inline const char* ThirdName(int klass) {
    static const char* names[4] = {"Grand Master", "Blade Master", "High Elf", "Duel Master"};
    return Third(klass) && (klass & 7) < 4 ? names[klass & 7] : nullptr;
}
}
