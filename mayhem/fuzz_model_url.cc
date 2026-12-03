// Model URL inference (model_types.cpp, model_paths): artifact kind / archive type / format / id
// derived from a download URL, plus the proto ABI for format-from-URL. The input is the URL.
#include <string>
#include "fuzz_common.h"
#include "rac/infrastructure/model_management/rac_model_registry.h"
#include "rac/infrastructure/model_management/rac_model_types.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz_quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::string url(reinterpret_cast<const char*>(data), size);
  const char* u = url.c_str();
  rac_archive_type_t at;
  rac_archive_type_from_path(u, &at);
  rac_model_artifact_info_t art = {};
  rac_artifact_infer_from_url(u, RAC_MODEL_FORMAT_UNKNOWN, &art);
  char id[64];
  rac_model_generate_id(u, id, sizeof id);
  char small[8];
  rac_model_generate_id(u, small, sizeof small);
  rac_model_id_from_url(u, id, sizeof id);
  rac_model_id_from_url(u, small, sizeof small);
  std::vector<uint8_t> req;
  fuzz_pb_bytes(req, 1, data, size);
  fuzz_call_proto(rac_model_format_from_url_proto, req.data(), req.size());
  fuzz_call_proto(rac_model_format_from_url_proto, data, size);
  return 0;
}
