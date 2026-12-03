// Structured-output JSON extraction + schema validation (structured_output.cpp,
// json_schema_to_gbnf.cpp) through the public proto ABI. Byte 0 picks the mode: even = the rest is
// LLM output text, wrapped as StructuredOutputParseRequest.text (field 2); odd = the rest is a raw
// serialized request (text + options.schema).
#include "fuzz_common.h"
#include "rac/features/llm/rac_llm_structured_output.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz_quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  std::vector<uint8_t> req;
  if (data[0] & 1) req.assign(data + 1, data + size);
  else fuzz_pb_bytes(req, 2, data + 1, size - 1);
  fuzz_call_proto(rac_structured_output_parse_proto, req.data(), req.size());
  fuzz_call_proto(rac_structured_output_validate_proto, req.data(), req.size());
  fuzz_call_proto(rac_structured_output_prepare_prompt_proto, req.data(), req.size());
  return 0;
}
