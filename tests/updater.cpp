#undef NDEBUG
#include "../src/updater.h"
#include <cassert>
#include <cstdio>
// The hash must match `git hash-object`, which is what GitHub lists for each file.
int main() {
    const char *path = "updater_sample.bin";
    FILE *f = fopen(path, "wb");
    fputs("hello\n", f);
    fclose(f);
    assert(Updater::blobHash(path) == "ce013625030ba8dba906f756967f9e9ca394464a");
    f = fopen(path, "wb");
    fclose(f);
    assert(Updater::blobHash(path) == "e69de29bb2d1d6434b8b29ae775ad8c2e48c5391");
    f = fopen(path, "wb");
    for (int i = 0; i < 200000; i++)
        fputc(i * 7 % 251, f);
    fclose(f);
    std::string big = Updater::blobHash(path);
    assert(big == "6815ac4e6f9c87682973bfe732fc601380fda7f1");
    printf("%s\n", big.c_str());
    remove(path);
    assert(Updater::blobHash("missing-file").empty());
}
