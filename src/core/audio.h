#pragma once
#include "codec.h"
namespace ace {
// Original sounds, synthesised at run time (no sample files). Returns a mono 16-bit WAV.
// cue: meow, purr, tap, chirp, sleep, click. pitch shifts the voice per character.
Bytes synthCue(const std::string& cue, float pitch, float volume, uint32_t seed);
}
