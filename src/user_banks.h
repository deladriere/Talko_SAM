// SPDX-License-Identifier: MIT
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace Editor {
constexpr unsigned UserBanks = 5, UserSlots = 10, TextBytes = 96, ReplyBytes = 224;
struct Slot {
  char kind;  // T = English, P = SAM
  char text[TextBytes + 1];
};
struct BankData { Slot slots[UserSlots]; };
struct Pronunciation { char codes[122]; };
const char *convert(const Slot &slot, Pronunciation &result);
void begin();
void disconnect();
const Slot &slot(unsigned bank, unsigned position);
void command(char *line, char *reply, uint8_t voice);
bool valid(const BankData &bank);
namespace Storage {
enum class Result { Empty, Loaded, Failed };
bool begin();
Result read(unsigned bank, BankData &data);
bool save(unsigned bank, const BankData &data);
}
}
