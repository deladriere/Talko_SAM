// SPDX-License-Identifier: MIT
// Transaction format and storage adapted from Talko Kanabot 1.0.
#include "user_banks.h"
#include "speech.h"
#include <reciter.h>
#include <cstdio>
#include <cstring>

namespace Editor {
namespace {
BankData saved[UserBanks]{}, draft;
bool mounted, readable[UserBanks];
int draftBank = -1;
unsigned received;

// Use exactly the engine's longest-match order. Exclude its internal '*' codes.
bool symbol(const char *&p) {
  static const char pairs[] =
    "IYIHEHAEAAAHAOUHAXIXERUXOHRXLXWXYXWHNXDXSHTH/H/XZHDHCH"
    "EYAYOYAWOWUWGXKXULUMUN";
  if (p[1]) {
    for (auto code = pairs; *code; code += 2) {
      if (code[0] == p[0] && code[1] == p[1]) { p += 2; return true; }
    }
  }
  if (!strchr("RLWYMNQSFZVJBDGPTK", *p)) return false;
  ++p;
  return true;
}

int digit(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

// A slot on the wire is T or P followed by the hex text, or T- for empty.
bool decode(const char *arg, Slot &out) {
  if (!arg || (*arg != 'T' && *arg != 'P')) return false;
  out = {};
  out.kind = *arg++;
  if (!strcmp(arg, "-")) return true;
  size_t n = strlen(arg);
  if (!n || n % 2 || n > TextBytes * 2) return false;
  for (size_t i = 0; i < n; i += 2) {
    int a = digit(arg[i]), b = digit(arg[i+1]);
    if (a < 0 || b < 0) return false;
    out.text[i/2] = char(a * 16 + b);
    if (out.text[i/2] < 32 || out.text[i/2] > 126) return false;
  }
  return true;
}

void encode(const Slot &s, char *p) {
  const char hex[] = "0123456789abcdef";
  *p++ = s.kind;
  if (!*s.text) *p++ = '-';
  for (auto t = s.text; *t; ++t) {
    *p++ = hex[unsigned(*t) >> 4];
    *p++ = hex[*t & 15];
  }
  *p = 0;
}
}

const char *convert(const Slot &s, Pronunciation &result) {
  char input[256]{};
  if ((s.kind != 'T' && s.kind != 'P') || !memchr(s.text, 0, sizeof s.text))
    return "TEXT";
  unsigned n = 0;
  for (char c : s.text) {
    if (!c) break;
    if (c >= 'a' && c <= 'z') c -= 32;
    if (s.kind == 'T' && !(c >= 'A' && c <= 'Z') &&
        !(c >= '0' && c <= '9') && !strchr(" .,?!'-", c)) return "TEXT";
    input[n++] = c;
  }
  if (!n) { result.codes[0] = 0; return nullptr; }
  if (s.kind == 'T') {
    input[n] = '[';
    if (!TextToPhonemes(input)) return "LENGTH";
    auto end = static_cast<char *>(memchr(input, 155, sizeof input));
    if (!end) return "LENGTH";
    *end = 0;
  }
  bool sound = false;
  unsigned count = 0;
  for (const char *p = input; *p;) {
    // At most three parser entries per symbol, leaving room for breath breaks.
    if (++count > 64) return "LENGTH";
    if (strchr(" .,?-", *p)) { ++p; continue; }
    if (!symbol(p)) return "PHONEME";
    sound = true;
    if (*p >= '1' && *p <= '8') ++p;
  }
  if (!sound) return "TEXT";
  strcpy(result.codes, input);
  return nullptr;
}

bool valid(const BankData &bank) {
  Pronunciation result;
  for (const Slot &s : bank.slots) if (convert(s, result)) return false;
  return true;
}

void begin() {
  mounted = Storage::begin();
  if (!mounted) return;
  for (unsigned i = 0; i < UserBanks; ++i) {
    BankData data{};
    for (auto &s : data.slots) s.kind = 'T';
    readable[i] = Storage::read(i, data) != Storage::Result::Failed;
    if (readable[i]) saved[i] = data;
  }
}

void disconnect() { draftBank = -1; received = 0; }

const Slot &slot(unsigned bank, unsigned position) { return saved[bank].slots[position]; }

void command(char *line, char *reply, uint8_t voice) {
  char *cursor = nullptr;
  char *verb = strtok_r(line, " ", &cursor);
  auto token = [&]() { return strtok_r(nullptr, " ", &cursor); };
  char *arg = token(), *pos = token(), *payload = token();
  strcpy(reply, "ERR COMMAND");
  if (!verb || token()) return;
  if (!strcmp(verb, "INFO") && !arg) {
    snprintf(reply, ReplyBytes, "OK INFO 1.1 %s", mounted ? "READY" : "READONLY");
    return;
  }
  if (!strcmp(verb, "STOP") && !arg) { stopSpeech(); strcpy(reply,"OK STOP"); return; }
  auto parse = [&](const char *raw, Slot &s, Pronunciation &pr) {
    const char *error = decode(raw, s) ? convert(s, pr) : "TEXT";
    if (error) snprintf(reply, ReplyBytes, "ERR %s", error);
    return !error;
  };
  if ((!strcmp(verb,"PREVIEW") || !strcmp(verb,"CHECK")) && !pos) {
    Slot s;
    Pronunciation pr;
    if (!parse(arg, s, pr)) return;
    if (!*s.text) { strcpy(reply,"ERR TEXT"); return; }
    if (!strcmp(verb,"PREVIEW")) {
      stopSpeech();
      triggerSpeech(pr.codes, s.text, true, voice);
    }
    snprintf(reply, ReplyBytes, "OK CODES %s", pr.codes);
    return;
  }
  if (!arg || strlen(arg) != 2 || arg[0] != 'U' || arg[1] < '1' || arg[1] > '5') {
    strcpy(reply,"ERR BANK"); return;
  }
  int b = arg[1] - '1';
  if (!mounted || !readable[b]) { strcpy(reply,"ERR STORAGE"); return; }
  int i = !pos ? -1 : !strcmp(pos,"10") ? 9 :
          strlen(pos) == 1 && *pos >= '1' && *pos <= '9' ? *pos - '1' : -1;
  if (!strcmp(verb,"READ") && i >= 0 && !payload) {
    strcpy(reply,"OK SLOT ");
    encode(saved[b].slots[i], reply + 8);
  } else if (!strcmp(verb,"BEGIN") && !pos) {
    draftBank = b;
    received = 0;
    strcpy(reply,"OK BEGIN");
  } else if (!strcmp(verb,"PUT") && b == draftBank && i >= 0) {
    Pronunciation pr;
    received &= ~(1u << i);
    if (!parse(payload,draft.slots[i],pr)) return;
    received |= 1u << i;
    strcpy(reply,"OK PUT");
  } else if (!strcmp(verb,"SAVE") && b == draftBank && !pos) {
    if (received != (1u << UserSlots) - 1) strcpy(reply,"ERR INCOMPLETE");
    else if (isSpeaking() || isStuttering()) strcpy(reply,"ERR BUSY");
    else if (!Storage::save(b, draft)) strcpy(reply,"ERR STORAGE");
    else {
      saved[b] = draft;
      disconnect();
      strcpy(reply,"OK SAVE");
    }
  }
}
}
