// Solution YAML config loader (solutions/config_loader.cpp YamlParser, solution_converter,
// operator registry / pipeline graph build). The pipeline is created and destroyed, never started.
#include <string>
#include "fuzz_common.h"
#include "rac/solutions/rac_solution.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz_quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::string text(reinterpret_cast<const char*>(data), size);  // NUL-terminated copy
  rac_solution_handle_t h = nullptr;
  if (rac_solution_create_from_yaml(text.c_str(), &h) == RAC_SUCCESS && h) rac_solution_destroy(h);
  return 0;
}
