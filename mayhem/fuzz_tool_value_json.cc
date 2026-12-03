// JSON <-> ToolValue / JSON-schema converters (rac_tool_value_json.cpp, schema-to-JSON).
// Byte 0 picks the mode: 0 = the rest is JSON text (wrapped as StringValue.value, field 1) ->
// ToolValue -> JSON round trip; 1 = the rest is a ToolValue proto -> JSON;
// 2 = the rest is a JSONSchema proto -> JSON.
#include "fuzz_common.h"
#include "rac/features/llm/rac_llm_schema_to_json.h"
#include "rac/features/llm/rac_tool_calling.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz_quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  const uint8_t* p = data + 1;
  size_t n = size - 1;
  switch (data[0] % 3) {
    case 0: {
      std::vector<uint8_t> req;
      fuzz_pb_bytes(req, 1, p, n);
      rac_proto_buffer_t tv;
      rac_proto_buffer_init(&tv);
      fuzz_call_proto(rac_tool_value_from_json_proto, p, n);  // raw bytes as the string proto
      if (rac_tool_value_from_json_proto(req.data(), req.size(), &tv) == RAC_SUCCESS && tv.data)
        fuzz_call_proto(rac_tool_value_to_json_proto, tv.data, tv.size);
      rac_proto_buffer_free(&tv);
      break;
    }
    case 1: fuzz_call_proto(rac_tool_value_to_json_proto, p, n); break;
    default: fuzz_call_proto(rac_structured_output_schema_to_json_proto, p, n); break;
  }
  return 0;
}
