#include "misc_table.h"

#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace QuestRewardReset {
namespace {

auto SplitLines(std::string_view text) -> std::vector<std::string> {
	std::vector<std::string> lines;
	std::size_t start = 0;
	while (start < text.size()) {
		const auto end = text.find('\n', start);
		const auto length = end == std::string_view::npos ? text.size() - start : end - start;
		auto line = std::string(text.substr(start, length));
		if (!line.empty() && line.back() == '\r') {
			line.pop_back();
		}
		if (!line.empty()) {
			lines.push_back(std::move(line));
		}
		if (end == std::string_view::npos) {
			break;
		}
		start = end + 1;
	}
	return lines;
}

auto SplitTsv(std::string_view line) -> std::vector<std::string_view> {
	std::vector<std::string_view> fields;
	std::size_t start = 0;
	while (true) {
		const auto end = line.find('\t', start);
		if (end == std::string_view::npos) {
			fields.push_back(line.substr(start));
			break;
		}
		fields.push_back(line.substr(start, end - start));
		start = end + 1;
	}
	return fields;
}

auto NormalizeTsvFields(std::string_view line, std::size_t expectedCount) -> std::vector<std::string> {
	const auto splitFields = SplitTsv(line);
	std::vector<std::string> fields;
	fields.reserve(std::max(splitFields.size(), expectedCount));
	for (const auto field : splitFields) {
		fields.emplace_back(field);
	}
	while (fields.size() > expectedCount && fields.back().empty()) {
		fields.pop_back();
	}
	if (fields.size() > expectedCount) {
		throw std::runtime_error("misc.txt row has non-empty columns beyond the active table schema");
	}
	fields.resize(expectedCount);
	return fields;
}

auto JoinTsv(const std::vector<std::string>& fields) -> std::string {
	std::string line;
	for (std::size_t i = 0; i < fields.size(); ++i) {
		if (i != 0) {
			line.push_back('\t');
		}
		line += fields[i];
	}
	return line;
}

auto HeaderFields(std::string_view line) -> std::vector<std::string_view> {
	if (line.starts_with("\xEF\xBB\xBF")) {
		line.remove_prefix(3);
	}
	return SplitTsv(line);
}

} // namespace

auto MergeMiscRows(std::string_view existing, std::string_view supplied) -> std::string {
	const auto existingLines = SplitLines(existing);
	const auto suppliedLines = SplitLines(supplied);
	if (existingLines.empty() || suppliedLines.size() != 4) {
		throw std::runtime_error("misc.txt or embedded token rows have an unexpected layout");
	}
	const auto header = HeaderFields(existingLines.front());
	const auto sourceHeader = HeaderFields(suppliedLines.front());
	if (header.empty() || sourceHeader.empty()) {
		throw std::runtime_error("misc.txt is missing its column header");
	}
	std::map<std::string, std::size_t> targetColumns;
	for (std::size_t i = 0; i < header.size(); ++i) {
		if (header[i].empty() || !targetColumns.emplace(std::string(header[i]), i).second) {
			throw std::runtime_error("misc.txt has an empty or duplicate column name");
		}
	}
	std::set<std::string> sourceColumnNames;
	std::size_t sourceCodeColumn = sourceHeader.size();
	for (std::size_t i = 0; i < sourceHeader.size(); ++i) {
		if (sourceHeader[i].empty() || !sourceColumnNames.insert(std::string(sourceHeader[i])).second) {
			throw std::runtime_error("embedded misc.txt header has an empty or duplicate column name");
		}
		if (sourceHeader[i] == "code") {
			sourceCodeColumn = i;
		}
	}
	if (sourceCodeColumn == sourceHeader.size()) {
		throw std::runtime_error("embedded misc.txt header is missing the code column");
	}
	std::size_t codeColumn = header.size();
	std::size_t spellDescColumn = header.size();
	std::size_t spellDescStrColumn = header.size();
	std::size_t spellDescStr2Column = header.size();
	std::size_t creatorColumn = header.size();
	for (std::size_t i = 0; i < header.size(); ++i) {
		if (header[i] == "code") {
			codeColumn = i;
		} else if (header[i] == "spelldesc") {
			spellDescColumn = i;
		} else if (header[i] == "spelldescstr") {
			spellDescStrColumn = i;
		} else if (header[i] == "spelldescstr2") {
			spellDescStr2Column = i;
		} else if (header[i] == "*Creator") {
			creatorColumn = i;
		}
	}
	if (codeColumn == header.size()) {
		throw std::runtime_error("misc.txt is missing a code column");
	}

	std::set<std::string> expectedCodes;
	std::map<std::string, std::string> rowsByCode;
	for (std::size_t lineIndex = 1; lineIndex < suppliedLines.size(); ++lineIndex) {
		const auto sourceFields = NormalizeTsvFields(suppliedLines[lineIndex], sourceHeader.size());
		const auto& code = sourceFields[sourceCodeColumn];
		if (code != "rt1" && code != "rt2" && code != "rt3") {
			throw std::runtime_error("embedded misc.txt token row has an unexpected item code");
		}
		if (!expectedCodes.insert(code).second) {
			throw std::runtime_error("embedded misc.txt token rows repeat an item code");
		}
		std::vector<std::string> fields(header.size());
		for (std::size_t sourceColumn = 0; sourceColumn < sourceHeader.size(); ++sourceColumn) {
			if (sourceHeader[sourceColumn] == "*Creator") {
				continue;
			}
			const auto targetColumn = targetColumns.find(std::string(sourceHeader[sourceColumn]));
			if (targetColumn != targetColumns.end()) {
				fields[targetColumn->second] = sourceFields[sourceColumn];
			} else if (!sourceFields[sourceColumn].empty()) {
				throw std::runtime_error("misc.txt is missing column '" + std::string(sourceHeader[sourceColumn])
					+ "' required by token '" + code + "'; its nonempty value cannot be discarded");
			}
		}
		if (creatorColumn < fields.size()) {
			fields[creatorColumn] = "MadMike";
		}
		if (codeColumn >= fields.size() || fields[codeColumn] != code) {
			throw std::runtime_error("embedded misc.txt token row could not be mapped to the active table schema");
		}
		rowsByCode.emplace(code, JoinTsv(fields));
	}
	if (expectedCodes.size() != 3) {
		throw std::runtime_error("embedded misc.txt rows do not contain all three reset tokens");
	}

	std::set<std::string> foundCodes;
	std::vector<std::pair<std::string, std::string>> replacements;
	for (std::size_t i = 1; i < existingLines.size(); ++i) {
		const auto fields = SplitTsv(existingLines[i]);
		if (fields.size() <= codeColumn || rowsByCode.find(std::string(fields[codeColumn])) == rowsByCode.end()) {
			continue;
		}
		const std::string code(fields[codeColumn]);
		if (!foundCodes.insert(code).second) {
			throw std::runtime_error("misc.txt already has a conflicting reset-token row");
		}
		const auto expectedLine = rowsByCode.at(code);
		if (existingLines[i] == expectedLine) {
			continue;
		}
		const auto normalizedFields = NormalizeTsvFields(existingLines[i], header.size());
		const auto expectedFields = SplitTsv(expectedLine);
		bool matchesExceptMetadata = normalizedFields.size() == expectedFields.size();
		for (std::size_t field = 0; matchesExceptMetadata && field < normalizedFields.size(); ++field) {
			if (field != spellDescColumn && field != spellDescStrColumn && field != spellDescStr2Column
				&& field != creatorColumn
				&& normalizedFields[field] != expectedFields[field]) {
				matchesExceptMetadata = false;
			}
		}
		if (!matchesExceptMetadata) {
			throw std::runtime_error("misc.txt already has a conflicting reset-token row");
		}
		replacements.emplace_back(existingLines[i], expectedLine);
	}

	std::vector<std::string> missing;
	for (const auto& [code, row] : rowsByCode) {
		if (foundCodes.find(code) == foundCodes.end()) {
			missing.push_back(row);
		}
	}
	if (missing.empty() && replacements.empty()) {
		return std::string(existing);
	}

	const std::string newline = existing.find("\r\n") != std::string_view::npos ? "\r\n" : "\n";
	std::string result(existing);
	for (const auto& [oldLine, newLine] : replacements) {
		auto position = result.find(oldLine);
		while (position != std::string::npos) {
			const auto end = position + oldLine.size();
			const bool startsLine = position == 0 || result[position - 1] == '\n';
			const bool endsLine = end == result.size() || result[end] == '\n'
				|| (result[end] == '\r' && end + 1 < result.size() && result[end + 1] == '\n');
			if (startsLine && endsLine) {
				break;
			}
			position = result.find(oldLine, position + 1);
		}
		if (position == std::string::npos) {
			throw std::runtime_error("misc.txt reset-token metadata row could not be updated safely");
		}
		result.replace(position, oldLine.size(), newLine);
	}
	if (result.empty() || result.back() != '\n') {
		result += newline;
	}
	for (std::size_t i = 0; i < missing.size(); ++i) {
		result += missing[i];
		result += newline;
	}
	return result;
}

} // namespace QuestRewardReset
