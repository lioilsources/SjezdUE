// Makes a symbol visible to the other engine modules. Not SJEZDSIM_API from the engine build: that one expands to
// DLLEXPORT, which only engine headers define. Mac, iOS and Android all build with clang.
#pragma once
#define SJEZD_API __attribute__((visibility("default")))
