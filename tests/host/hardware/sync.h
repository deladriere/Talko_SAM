#pragma once
inline unsigned save_and_disable_interrupts() { return 0; }
inline void restore_interrupts(unsigned) {}
