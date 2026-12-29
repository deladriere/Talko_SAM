// Feed pin transitions through the same ISR and loop as the RP2040.
#include <cassert>
#include "../../src/main.cpp"
#include "panel_test.h"

static void turn(int direction) {
  for (int step : {1,2,1,2}) {
    pins ^= 1u << ((direction > 0) == (step == 1) ? EncoderA : EncoderB);
    encoderInterrupt();
  }
}

void panelChecks() {
  lastEncoderState = encoderState();
  pins &= ~(1u << ModeA);
  mode = pendingMode = readMode();
  assert(mode==Speak);
  turn(1);
  loop();
  assert(selectedBank == 1);
  for (int i=0;i<18;i++) turn(1);
  turn(-1);
  loop();
  assert(selectedBank == 13 && hostSegments == 0x3e);
  turn(1);
  loop();
  assert(hostSegments == Digits[5]);
  for (int i=0;i<18;i++) turn(-1);
  turn(1);
  loop();
  assert(selectedBank==1);
  fxPage = true;
  for (int i=0;i<9;i++) turn(1);
  turn(-1);
  loop();
  assert(unsigned(selectedFx)==unsigned(Fx::Count)-2);
  for (int i=0;i<9;i++) turn(-1);
  turn(1);
  loop();
  assert(unsigned(selectedFx)==1 && (hostSegments & 128));
  pins |= 1u << ModeA;
  loop(); loop();
  assert(mode==Gate && hostSegments==(0x3d|128));
  pins &= ~(1u << ModeB);
  loop(); loop();
  assert(mode==Queue && hostSegments==(0x67|128));
  assert(showMode);
  for (int i=0;i<8;i++) loop();
  assert(hostSegments==(FxGlyphs[1]|128));
  voiceGesture=true;
  voiceTurnAt=5000;
  lastActivityAt=5000;
  updateDisplay(5000,2);
  assert(hostSegments==(VoiceGlyphs[2]|128));
  updateDisplay(5085,2);
  assert(hostSegments==VoiceGlyphs[2]);
  voiceGesture=false;
  fxPage=false;
  selectedBank=10;
  selectedFx=Fx::Off;
  sound.filtered=0;
  // U1 in the storage fixture has the same IY4 in every slot.
  for(int i=0;i<3;i++){
    pins &= ~(1u<<GatePin);
    gateInterrupt(); loop();
    pins |= 1u<<GatePin;
    gateInterrupt(); loop();
  }
  checkPanelQueue(3);
  pins |= 1u<<ModeB;
  loop(); loop();
  checkPanelQueue(0);
  pins &= ~(1u<<GatePin);
  gateInterrupt(); loop();
  assert(isSpeaking());
  pins |= 1u<<GatePin;
  gateInterrupt(); loop();
  assert(!isSpeaking());
  puts("Encoder reversals, display, voice blink and switch / gate routing passed");
}
