// Think-tag splitting of LLM output (features/llm/rac_llm_thinking.cpp). The input is split on
// the first two NUL bytes into text, open tag and close tag.
#include <string>
#include "fuzz_common.h"
#include "rac/features/llm/rac_llm_thinking.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz_quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::string all(reinterpret_cast<const char*>(data), size);
  size_t a = all.find('\0');
  std::string text = all.substr(0, a);
  std::string open = "<think>", close = "</think>";
  if (a != std::string::npos) {
    size_t b = all.find('\0', a + 1);
    open = all.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1);
    if (b != std::string::npos) close = all.substr(b + 1);
  }
  const char *resp = nullptr, *think = nullptr;
  size_t rl = 0, tl = 0;
  rac_llm_extract_thinking(text.c_str(), &resp, &rl, &think, &tl);
  rac_llm_extract_thinking_with_tags(text.c_str(), open.c_str(), close.c_str(), &resp, &rl, &think,
                                     &tl);
  rac_llm_strip_thinking(text.c_str(), &resp, &rl);
  return 0;
}
