// WAV RIFF parser + PCM conversion (core/rac_audio_utils.cpp), then the resampler on its output.
#include <stdlib.h>
#include "fuzz_common.h"
#include "rac/core/rac_audio_utils.h"
#include "rac/core/rac_types.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz_quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  float* samples = nullptr;
  size_t n = 0;
  int32_t rate = 0;
  if (rac_audio_wav_to_float32(data, size, &samples, &n, &rate) == RAC_SUCCESS) {
    if (samples && n > 0 && rate > 0 && n <= (1u << 16)) {
      float* out = nullptr;
      size_t frames = 0;
      if (rac_audio_resample_f32(samples, n, rate, 16000, &out, &frames) == RAC_SUCCESS) rac_free(out);
    }
    rac_free(samples);
  }
  return 0;
}
