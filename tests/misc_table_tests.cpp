#include "../src/misc_table.h"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
using QuestRewardReset::MergeMiscRows;

constexpr std::string_view Seeds =
    "code\tname\tuseable\t*Creator\tunused\n"
    "rt1\tAkara\t1\tOther\t\n"
    "rt2\tCharsi\t1\tOther\t\n"
    "rt3\tLarzuk\t1\tOther\t\n";

int Checks = 0;

void Check(bool condition, const char* description) {
    if (!condition) throw std::runtime_error(description);
    ++Checks;
}

void Reject(std::string_view active, std::string_view seeds, std::string_view reason) {
    try {
        (void)MergeMiscRows(active, seeds);
    } catch (const std::runtime_error& error) {
        Check(std::string_view(error.what()).find(reason) != std::string_view::npos,
            "schema rejection did not report the expected reason");
        return;
    }
    throw std::runtime_error("invalid table was accepted");
}

void CheckSchemas() {
    const std::string active =
        "name\tmodcol\t*Creator\tcode\tuseable\r\n"
        "Keep\tcustom\tOriginal author\tkeep\t0\r\n\r\n";
    const auto mapped = MergeMiscRows(active, Seeds);
    Check(mapped == active
        + "Akara\t\tMadMike\trt1\t1\r\n"
          "Charsi\t\tMadMike\trt2\t1\r\n"
          "Larzuk\t\tMadMike\trt3\t1\r\n",
        "reordered columns, creator, blank extras, EOF append, or existing rows changed");
    Check(MergeMiscRows(mapped, Seeds) == mapped, "repeated merge changed installed rows");

    Check(MergeMiscRows("code\tname\tuseable\n", Seeds)
        == "code\tname\tuseable\nrt1\tAkara\t1\nrt2\tCharsi\t1\nrt3\tLarzuk\t1\n",
        "missing source creator or empty source columns should not add active columns");
    constexpr std::string_view noCreator = "code\nrt1\nrt2\nrt3\n";
    Check(MergeMiscRows("*Creator\tcode\n", noCreator)
        == "*Creator\tcode\nMadMike\trt1\nMadMike\trt2\nMadMike\trt3\n",
        "active creator column was not filled when the source has none");
    Check(MergeMiscRows("code\n", noCreator) == noCreator,
        "minimal schema changed without a creator column");
    Check(MergeMiscRows("code\n", "code\nrt1\t\t\nrt2\t\nrt3\t\n") == noCreator,
        "empty trailing row padding was rejected");
    Check(MergeMiscRows("\xEF\xBB\xBF" "code\n", "\xEF\xBB\xBF" "code\nrt1\nrt2\nrt3\n")
        == "\xEF\xBB\xBF" "code\nrt1\nrt2\nrt3\n", "UTF-8 BOM changed the column names");

    Reject("code\tname\n", Seeds, "missing column 'useable' required by token 'rt1'");
    Reject("code\n", "code\tlate\nrt1\t\nrt2\t\nrt3\tneeded\n",
        "missing column 'late' required by token 'rt3'");
    Reject("code\n", "code\tzero\nrt1\t0\nrt2\t\nrt3\t\n", "missing column 'zero'");
    Reject("code\n", "code\tspaces\nrt1\t \nrt2\t\nrt3\t\n", "missing column 'spaces'");
    Reject("code\tName\tuseable\n", Seeds, "missing column 'name'");

    for (const auto invalid : {"code\tcode\n", "code\t\tname\n", "code\t\n"}) {
        Reject(invalid, noCreator, "empty or duplicate column name");
    }
    for (const auto invalid : {"code\tcode\nrt1\nrt2\nrt3\n",
            "code\t\tname\nrt1\nrt2\nrt3\n", "code\t\nrt1\nrt2\nrt3\n"}) {
        Reject("code\n", invalid, "empty or duplicate column name");
    }
    Reject("name\n", noCreator, "missing a code column");
    Reject("code\n", "name\nrt1\nrt2\nrt3\n", "missing the code column");
    Reject("code\n", "code\nrt1\nrt1\nrt3\n", "repeat an item code");
    Reject("code\nrt1\nrt1\n", noCreator, "conflicting reset-token row");
    Reject("code\n", "code\nrt1\tunexpected\nrt2\nrt3\n", "non-empty columns beyond");

    // Older installs may have another creator; only plugin-owned metadata is repaired.
    const std::string legacy =
        "code\tname\tuseable\t*Creator\n"
        "xrt1\tAkara\t1\tOther\n"
        "rt1\tAkara\t1\tOther\n";
    const auto repaired = MergeMiscRows(legacy, Seeds);
    Check(repaired.find("\nxrt1\tAkara\t1\tOther\n") != std::string::npos,
        "metadata repair changed a substring in an unrelated row");
    Check(repaired.find("\nrt1\tAkara\t1\tMadMike\n") != std::string::npos,
        "existing reset-token creator was not repaired");
    Reject("code\tname\tuseable\t*Creator\nrt1\tForeign item\t1\tOther\n", Seeds,
        "conflicting reset-token row");
}

void CheckEmbeddedRows(const char* path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("cannot read embedded token row fixture");
    const std::string supplied {std::istreambuf_iterator<char>(input), {}};
    const auto end = supplied.find('\n');
    auto header = supplied.substr(0, end);
    if (!header.empty() && header.back() == '\r') header.pop_back();
    const auto merged = MergeMiscRows(header + "\t*Creator\n", supplied);
    std::size_t count = 0;
    for (auto at = merged.find("\tMadMike\n"); at != std::string::npos;
            at = merged.find("\tMadMike\n", at + 1)) ++count;
    Check(count == 3, "embedded token rows did not receive the creator field");
    Check(MergeMiscRows(merged, supplied) == merged, "embedded row merge is not repeatable");
}
}

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::runtime_error("expected the embedded token row fixture path");
        CheckSchemas();
        CheckEmbeddedRows(argv[1]);
        std::printf("Passed %d misc.txt checks\n", Checks);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
