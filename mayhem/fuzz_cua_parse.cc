// Computer-use-agent action parser (features/cua/cua.cpp): hand-rolled <tool_call> JSON scanner +
// coordinate rescale. Bytes 0-3 give the viewport, the rest is the model output text.
#include <string>
#include "fuzz_common.h"
#include "rac/features/cua/rac_cua.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz_quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 4) return -1;
  uint32_t w = (uint32_t(data[0]) << 8 | data[1]) + 1;
  uint32_t h = (uint32_t(data[2]) << 8 | data[3]) + 1;
  std::string text(reinterpret_cast<const char*>(data + 4), size - 4);
  rac_cua_action_t action;
  rac_cua_parse_action("fara", text.c_str(), w, h, &action);
  rac_proto_buffer_t out;
  rac_proto_buffer_init(&out);
  rac_cua_parse_action_proto("fara", text.c_str(), w, h, &out);
  rac_proto_buffer_free(&out);
  return 0;
}
