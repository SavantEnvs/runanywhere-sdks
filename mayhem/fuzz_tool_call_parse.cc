// Tool-call extraction from LLM output text (core/src/features/llm/tool_calling.cpp) through the
// public proto ABI. Byte 0 picks the mode: even = the rest is LLM output text, wrapped as
// ToolParseRequest.text (field 1); odd = the rest is a raw serialized request (text + options).
#include "fuzz_common.h"
#include "rac/features/llm/rac_tool_calling.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz_quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  std::vector<uint8_t> req;
  if (data[0] & 1) req.assign(data + 1, data + size);
  else fuzz_pb_bytes(req, 1, data + 1, size - 1);
  fuzz_call_proto(rac_tool_call_parse_proto, req.data(), req.size());
  fuzz_call_proto(rac_tool_call_validate_proto, req.data(), req.size());
  fuzz_call_proto(rac_tool_call_format_prompt_proto, req.data(), req.size());
  return 0;
}
