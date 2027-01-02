// split DIR STEP...: a recording on stdin into one file per step named, each beginning with the whole memory; prints how many steps there are
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
int main(int c, char** v) {
  uint32_t h[2]; if (fread(h, 8, 1, stdin) != 1) return 1;
  std::string head(h[1], 0); fread(head.data(), 1, h[1], stdin);
  size_t words = 0; for (const char* p = head.c_str(); *p;) { unsigned long long b, e; int n; if (sscanf(p, "%llx %llx%n", &b, &e, &n) != 2) break; words += (e - b) / 8; p += n; p += strspn(p, "\n"); }
  std::vector<uint64_t> m(words), d(words); struct __attribute__((packed)) H { uint32_t n; uint64_t a[3]; double w; char t[64]; } x; FILE* o = nullptr; int k = 2; uint32_t last = 0;
  while (fread(&x, sizeof x, 1, stdin) == 1 && fread(d.data(), 8, words, stdin) == words) {
    for (size_t i = 0; i < words; ++i) m[i] ^= d[i];
    const bool begins = k < c && x.n == (uint32_t)atoi(v[k]);
    if (begins) { if (o) pclose(o); char cmd[512]; snprintf(cmd, 512, "zstd -q -1 -T3 -f -o %s/%06u.zst", v[1], x.n); o = popen(cmd, "w"); fwrite(h, 8, 1, o); fwrite(head.data(), 1, h[1], o); ++k; }
    if (o) fwrite(&x, sizeof x, 1, o), fwrite(begins ? m.data() : d.data(), 8, words, o); last = x.n;
  }
  if (o) pclose(o);
  printf("%u\n", last + 1);
}
