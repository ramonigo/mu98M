#pragma once
// Quest[0..47] stores 192 legacy quest states. Bytes 48..49 are spare in
// the existing 50-byte persisted field and packet: 3x5-bit kills + 1 boss bit.
namespace DevinQuest {
constexpr int First = 4, Soldiers = 5, Final = 6;
constexpr bool IsQuest(int quest) { return quest >= First && quest <= Final; }
constexpr int Slot(int monster) { return monster >= 137 && monster <= 140 ? monster - 137 : -1; }
inline unsigned Read(const unsigned char* q) { return unsigned(q[48]) | (unsigned(q[49]) << 8); }
inline void Write(unsigned char* q, unsigned value) { q[48] = value & 255; q[49] = (value >> 8) & 255; }
inline int Count(const unsigned char* q, int monster) {
    const int slot = Slot(monster);
    return slot < 0 ? 0 : int((Read(q) >> (slot * 5)) & (slot == 3 ? 1u : 31u));
}
inline void Reset(unsigned char* q, int quest) {
    if (quest == Soldiers) Write(q, 0);
    else if (quest == Final) Write(q, Read(q) & 0x7fff);
}
inline bool Add(unsigned char* q, int quest, int monster, int limit) {
    const int slot = Slot(monster);
    if (slot < 0 || limit < 1 || limit > (slot == 3 ? 1 : 31)) return false;
    if ((quest == Soldiers && slot == 3) || (quest == Final && slot != 3) || !IsQuest(quest) || quest == First) return false;
    const int count = Count(q, monster);
    if (count >= limit) return false;
    Write(q, Read(q) + (1u << (slot * 5)));
    return true;
}
}
