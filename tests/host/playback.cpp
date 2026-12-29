#include "panel_test.h"
#include <cassert>
#include <cstdio>
#include "user_display.h"
#include "banks.h"
#include <random>

// Exercise the real PCM consumption, cutoff and console paths. Only hardware
// calls and SDK queues are simulated; this does not measure RP2040 timing.
#include "../../src/speech.cpp"

unsigned tick() {
  for (unsigned i = 0; i < CarrierCycles; ++i) audioInterrupt();
  return (hostPwmLevel * 256u + pwmPeriod / 2) / pwmPeriod;
}

void checkLabels() {
  triggerSpeech("HELLO", "HELLO", false, 0);
  serviceSpeechConsole();
  assert(Serial.tx.empty()); // A waiting trigger has not been uttered yet.

  Phrase next;
  assert(queue_try_remove(&phrases, &next));
  renderEpoch.store(next.epoch);
  Serial.capacity = 0;
  Label *label = &next.label;
  outputSample(&label, 200);
  serviceSpeechConsole();
  assert(Serial.tx.empty()); // A busy host must not block the panel.
  Serial.capacity = 64;
  serviceSpeechConsole();
  assert(Serial.tx == "HELLO\r\n");
  serviceSpeechConsole();
  assert(Serial.tx == "HELLO\r\n");
  tick();
  puts("USB serial: one label at phrase start; pending trigger and backpressure checked");
}

void checkGateTail(Fx effect) {
  setEffect(effect, 0);
  tick();
  renderEpoch.store(gateEpoch.load());
  setEffect(effect, effect == Fx::Delay ? 71 : 4095);
  for (unsigned i = 0; i < 5000; ++i) {
    outputSample(nullptr, 230);
    tick();
  }

  // Queue extra dry speech and another phrase, then close the middle-mode gate.
  for (unsigned i = 0; i < 64; ++i) outputSample(nullptr, 230);
  triggerSpeech("GOODBYE", "GOODBYE", false, 0);
  setErrorHeld(true);
  stopSpeech();
  unsigned audibleTail = tick() != Silence;
  assert(readIndex.load() == writeIndex.load());
  assert(historyCount == 0 && playedPhoneme.load() == 0 && !isStuttering());

  const auto stoppedAt = writeIndex.load();
  assert(queue_is_empty(&phrases));
  assert(writeIndex.load() == stoppedAt);
  for (unsigned i = 0; i < 1000; ++i) audibleTail += tick() != Silence;
  assert(audibleTail > 0);

  // Bypass and switching at zero must still clear old echoes.
  setEffect(effect, 0);
  assert(tick() == Silence);
  setEffect(Fx::Off, 0);
  assert(tick() == Silence);
  setEffect(effect, effect == Fx::Delay ? 71 : 4095);
  for (unsigned i = 0; i < 5000; ++i) assert(tick() == Silence);
  setErrorHeld(false);
  printf("%s: dry speech/pending trigger stop, tail rings out, bypass clears tail\n",
         effect == Fx::Delay ? "Delay" : "Reverb");
}

void checkQuietTail(Fx effect) {
  // A signed feedback shift used to leave a repeating -1 for negative taps.
  for (int adc : {1100, 1770, 2048, 3100, 4095}) {
    processOutputFx(Silence, {Fx::Off, 0});
    setEffect(effect, adc);
    auto fx = effectSettings();
    for (unsigned i = 0; i < 8192; ++i)
      processOutputFx(i % 3 == 0 ? 20 : 232, fx);
    unsigned audible = 0;
    for (unsigned i = 0; i < SpeechSampleRate * 12; ++i) {
      auto value = processOutputFx(Silence, fx);
      if (i < SpeechSampleRate) audible += value != Silence;
      if (i >= SpeechSampleRate * 10) assert(value == Silence);
    }
    assert(audible);
  }
  printf("%s: natural decay to exact silence at five knob positions\n",
         effect == Fx::Reverb ? "Reverb" : "Delay");
}

void editorChecks();
int main() {
  setupSpeech();
  editorChecks();
  checkLabels();
  checkGateTail(Fx::Delay);
  checkGateTail(Fx::Reverb);
  checkQuietTail(Fx::Reverb);
  checkQuietTail(Fx::Delay);
  panelChecks();
}

namespace Editor::Storage {
BankData storage{};
bool fail = false, written = false;
bool begin() { return true; }
Result read(unsigned, BankData &d) {
  if (!written) return Result::Empty;
  d = storage;
  return Result::Loaded;
}
bool save(unsigned, const BankData &d) {
  if (fail || !valid(d)) return false;
  storage = d;
  written = true;
  return true;
}
}

std::string sendCommand(std::string line) {
  char reply[Editor::ReplyBytes]{};
  Editor::command(line.data(),reply,0);
  return reply;
}

unsigned sampleCount;
void countSample(void *, unsigned char) { assert(++sampleCount < 1000000); }
void renderSlot(Editor::Slot s) {
  Editor::Pronunciation pr;
  if (auto err = Editor::convert(s,pr)) {
    fprintf(stderr,"%s %s\n",s.text,err);
    abort();
  }
  engineData = {};
  char input[256]{};
  strcpy(input,pr.codes);
  input[strlen(input)] = '\x9b';
  SetInput(input);
  sampleCount = 0;
  assert(SAMMain(countSample,nullptr) && sampleCount);
}

void editorChecks() {
  using namespace Editor;
  UserDisplay d;
  assert(d.prefix(0,1,1) && !d.prefix(100,1,1) && d.prefix(1000,1,1));
  assert(!d.prefix(1010,2,2) && d.prefix(2010,2,2) && !d.prefix(2310,2,2));
  begin();
  assert(sendCommand("READ U5 10") == "OK SLOT T-");
  assert(sendCommand("CHECK P34") == "ERR PHONEME");
  assert(sendCommand("CHECK T5b") == "ERR TEXT");
  assert(sendCommand("CHECK P2a") == "ERR PHONEME");
  assert(sendCommand("BEGIN U1") == "OK BEGIN");
  assert(sendCommand("PUT U1 1 T4869") == "OK PUT");
  assert(sendCommand("SAVE U1") == "ERR INCOMPLETE");
  disconnect();
  assert(sendCommand("SAVE U1") == "ERR COMMAND");
  assert(sendCommand("BEGIN U1") == "OK BEGIN");
  for(int i=1;i<=10;i++) assert(sendCommand("PUT U1 "+std::to_string(i)+" P495934")=="OK PUT");
  Storage::fail = true;
  assert(sendCommand("SAVE U1") == "ERR STORAGE");
  assert(sendCommand("READ U1 1") == "OK SLOT T-");
  Storage::fail = false;
  assert(sendCommand("SAVE U1") == "OK SAVE");
  assert(sendCommand("READ U1 10") == "OK SLOT P495934");
  for(int i=0;i<17;i++) triggerSpeech("YES",std::to_string(i).c_str(),false,0,true);
  Phrase next;
  assert(dropped == 1);
  for(int i=0;i<16;i++) {
    assert(queue_try_remove(&phrases,&next));
    assert(next.label.text == std::to_string(i));
  }
  triggerSpeech("YES","YES",false,0);
  triggerSpeech("NO","NO",false,1);
  assert(queue_try_remove(&phrases,&next) && !strcmp(next.label.text,"NO"));
  assert(queue_is_empty(&phrases));
  for (const auto &bank : banks) {
    for(unsigned i=0;i<bank.count;i++) {
      Slot s{bank.phonetic ? 'P' : 'T',{}};
      strcpy(s.text,bank.entries[i]);
      renderSlot(s);
    }
  }
  renderSlot({'T',"Hello human! Welcome to the future."});
  renderSlot({'T',"I'm a talking machine. One two three?"});
  renderSlot({'T',"1234567890"});
  renderSlot({'P',"/HEH4LOW WER4LD."});
  for (const char *unit : {"K","P","S","IY","AE4","SH","J","UL","T","Z","CH","N"}) {
    Slot s{'P',{}};
    while(strlen(s.text)+strlen(unit)<=64) strcat(s.text,unit);
    renderSlot(s);
  }
  std::mt19937 rng(1701);
  const char *tokens[] = {"AH","R","S","T","NX","UL","AY","CH","/H","K","G","P","UX","IY8","W","Z","SH","DX","J","M","AE4","B","N","L","F"," ",".","?",",","-"};
  for(unsigned i=0;i<500;i++) {
    Slot s{'P',"IY"};
    for(unsigned j=0;j<40;j++) strcat(s.text,tokens[rng()%30]);
    renderSlot(s);
  }
  puts("Editor conversions, storage recovery, FIFO, Speak, U timing and 500 stress cases passed");
}

void checkPanelQueue(unsigned count) {
  assert(phrases.items.size() == count);
}
