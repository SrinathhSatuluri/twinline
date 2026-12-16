// replay_main.cpp                                                  -*-C++-*-
//
// Stand-in for libFuzzer's driver in builds without -fsanitize=fuzzer: run
// LLVMFuzzerTestOneInput once on every file named on the command line (a
// directory means every regular file in it). Lets the fuzz corpus run as a
// regression test in every preset, GCC builds included.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size);

namespace {

int replayFile(const std::filesystem::path& path)
{
    std::ifstream             in(path, std::ios::binary);
    const std::vector<char>   raw((std::istreambuf_iterator<char>(in)),
                                  std::istreambuf_iterator<char>());
    std::vector<std::uint8_t> data(raw.begin(), raw.end());
    LLVMFuzzerTestOneInput(data.data(), data.size());
    return 1;
}

} // namespace

int main(int argc, char** argv)
{
    int replayed = 0;
    for (int i = 1; i < argc; ++i) {
        const std::filesystem::path path(argv[i]);
        if (std::filesystem::is_directory(path)) {
            for (const auto& entry : std::filesystem::directory_iterator(path)) {
                if (entry.is_regular_file()) {
                    replayed += replayFile(entry.path());
                }
            }
        }
        else {
            replayed += replayFile(path);
        }
    }
    std::printf("replayed %d input(s)\n", replayed);
    return replayed > 0 ? 0 : 1;
}
