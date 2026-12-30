// ban GEN: 100 s mot lan ghi so do PGO ra /pgo-proto (libgcov tu cong don)
#include <cstdio>
#include <sys/stat.h>
#include <thread>
#include <chrono>
extern "C" void __gcov_dump(void); extern "C" void __gcov_reset(void);
namespace { struct D { D() { new std::thread([] { for (int i = 1;; ++i) { std::this_thread::sleep_for(std::chrono::seconds(100)); mkdir("sdmc:/pgo-proto", 0777); __gcov_dump(); __gcov_reset(); std::fprintf(stderr, "[nx] pgo ghi lan %d\n", i); } }); } } g_d; }
