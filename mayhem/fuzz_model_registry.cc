// Model registry fed a serialized runanywhere.v1.ModelInfo (model_registry_proto.cpp,
// model_registry_convert.cpp, model_types.cpp): register, update, then read every model back as
// C structs (rac_model_info_copy / artifact deep copy, upstream fix d14113ed8a) and as protos.
// A fresh registry per input, so no state carries over.
#include "fuzz_common.h"
#include "rac/infrastructure/model_management/rac_model_registry.h"
#include "rac/infrastructure/model_management/rac_model_types.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz_quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  rac_model_registry_handle_t reg = nullptr;
  if (rac_model_registry_create(&reg) != RAC_SUCCESS || !reg) return 0;
  rac_model_registry_register_proto(reg, data, size);
  rac_model_registry_update_proto(reg, data, size);

  rac_model_info_t** models = nullptr;
  size_t count = 0;
  if (rac_model_registry_get_all(reg, &models, &count) == RAC_SUCCESS && models) {
    for (size_t i = 0; i < count; i++) {
      rac_model_info_t* copy = rac_model_info_copy(models[i]);
      if (copy) rac_model_info_free(copy);
      if (models[i] && models[i]->id) {
        rac_proto_buffer_t one;
        rac_proto_buffer_init(&one);
        rac_model_registry_get_proto_buffer(reg, models[i]->id, &one);
        rac_proto_buffer_free(&one);
      }
    }
    rac_model_info_array_free(models, count);
  }
  rac_proto_buffer_t out;
  rac_proto_buffer_init(&out);
  rac_model_registry_list_proto_buffer(reg, &out);
  rac_proto_buffer_free(&out);
  rac_proto_buffer_init(&out);
  rac_model_registry_query_proto_buffer(reg, data, size, &out);
  rac_proto_buffer_free(&out);
  rac_model_registry_destroy(reg);
  return 0;
}
