#pragma once
#include <cstdint>
#include <vector>
struct RAM;
struct AudioWrite {uint16_t offset,value;};
struct AudioChannel {
 bool dma=false,active=false,manual=false,low=false;
 uint32_t pointer=0,words=0;uint16_t word=0;int32_t countdown=0;int16_t sample=0;
};
struct PaulaAudio {
 // The functional raster is exactly 50 fields/s, 312*227 clocks/field.
 // Analog filters, DMA bus contention and audio IRQs are outside this mixer.
 static constexpr uint32_t clock_rate=312*227*50;
 uint32_t sample_rate;uint64_t phase=0;AudioChannel channels[4]{};
 std::vector<int16_t> pcm;
 explicit PaulaAudio(uint32_t rate=44100);
};
void audio_commit(RAM&,unsigned clocks);
