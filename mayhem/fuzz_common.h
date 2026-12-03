// Shared helpers for the runanywhere-sdks harnesses.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>

#include "rac/core/rac_logger.h"
#include "rac/foundation/rac_proto_buffer.h"

// The logger defaults to INFO and writes every parse failure; set it once, before any input runs,
// and never change it per input.
static inline void fuzz_quiet_logger() { rac_logger_set_min_level(RAC_LOG_FATAL); }

// Encode a length-delimited protobuf field (wire type 2) carrying `payload`.
static inline void fuzz_pb_bytes(std::vector<uint8_t>& out, uint32_t field, const uint8_t* p,
                                 size_t n) {
  uint64_t key = (uint64_t(field) << 3) | 2;
  while (key >= 0x80) { out.push_back(uint8_t(key | 0x80)); key >>= 7; }
  out.push_back(uint8_t(key));
  uint64_t len = n;
  while (len >= 0x80) { out.push_back(uint8_t(len | 0x80)); len >>= 7; }
  out.push_back(uint8_t(len));
  out.insert(out.end(), p, p + n);
}

// Call a `*_proto(bytes, size, out)` ABI and release its result.
template <typename F>
static inline void fuzz_call_proto(F fn, const uint8_t* p, size_t n) {
  rac_proto_buffer_t out;
  rac_proto_buffer_init(&out);
  fn(p, n, &out);
  rac_proto_buffer_free(&out);
}
