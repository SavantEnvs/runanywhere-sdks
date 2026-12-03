// Downloaded model archive extraction (infrastructure/extraction/rac_extraction.cpp): archive-type
// sniffing, zip-slip / symlink checks and the libarchive read loop (zip, tar.gz, tar.bz2).
// The input is written to a scratch file under $TMPDIR and extracted into a fresh scratch
// directory, which is removed again before returning.
#include <ftw.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <unistd.h>
#include "fuzz_common.h"
#include "rac/infrastructure/extraction/rac_extraction.h"

static int rm_entry(const char* p, const struct stat*, int, struct FTW*) { return remove(p); }

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz_quiet_logger(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  const char* tmp = getenv("TMPDIR");
  std::string base = (tmp && *tmp) ? tmp : "/tmp";
  std::string file = base + "/rac_fuzz_archive_XXXXXX";
  std::string dir = base + "/rac_fuzz_out_XXXXXX";
  int fd = mkstemp(&file[0]);
  if (fd < 0) return 0;
  size_t off = 0;
  while (off < size) {
    ssize_t w = write(fd, data + off, size - off);
    if (w <= 0) break;
    off += size_t(w);
  }
  close(fd);
  if (mkdtemp(&dir[0])) {
    rac_archive_type_t type;
    rac_detect_archive_type(file.c_str(), &type);
    rac_extraction_result_t res = {};
    rac_extract_archive_native(file.c_str(), dir.c_str(), nullptr, nullptr, nullptr, &res);
    nftw(dir.c_str(), rm_entry, 16, FTW_DEPTH | FTW_PHYS);
  }
  unlink(file.c_str());
  return 0;
}
