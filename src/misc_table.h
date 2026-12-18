#pragma once

#include <string>
#include <string_view>

namespace QuestRewardReset {

// Prepares the complete merge in memory; does not read or write files.
auto MergeMiscRows(std::string_view existing, std::string_view supplied) -> std::string;

} // namespace QuestRewardReset
