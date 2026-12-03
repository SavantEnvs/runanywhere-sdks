// Backend HTTP JSON responses parsed into C structs (infrastructure/network/auth_manager.cpp,
// api_types.cpp). (rac_telemetry_manager_parse_response is declared but has no definition.) Byte 0 picks the parser, the rest is the body.
// Auth state is global, so it is reset after every input.
#include <string>
#include "fuzz_common.h"
#include "rac/infrastructure/network/rac_api_types.h"
#include "rac/infrastructure/network/rac_auth_manager.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz_quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  std::string body(reinterpret_cast<const char*>(data + 1), size - 1);
  switch (data[0] % 4) {
    case 0: rac_auth_handle_authenticate_response(body.c_str()); break;
    case 1: rac_auth_handle_refresh_response(body.c_str()); break;
    case 2: {
      rac_auth_response_t resp = {};
      if (rac_auth_response_from_json(body.c_str(), &resp) == 0) rac_auth_response_free(&resp);
      break;
    }
    default: {
      rac_api_error_t err = {};
      rac_api_error_from_response(400 + data[0] % 200, body.c_str(), "https://api.example/v1", &err);
      rac_api_error_free(&err);
      break;
    }
  }
  rac_auth_reset();
  return 0;
}
