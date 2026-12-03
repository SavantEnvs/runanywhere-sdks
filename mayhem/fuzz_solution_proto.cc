// Solution config from a serialized SolutionConfig proto (solution_converter, operator_registry,
// pipeline graph construction). Created and destroyed, never started.
#include "fuzz_common.h"
#include "rac/solutions/rac_solution.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz_quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  rac_solution_handle_t h = nullptr;
  if (rac_solution_create_from_proto(data, size, &h) == RAC_SUCCESS && h) rac_solution_destroy(h);
  return 0;
}
