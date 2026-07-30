#include <filesystem>
#include <variant>
#include <vector>

namespace fs = std::filesystem;

struct MakeDir {
	fs::path dir;

	bool operator==(const MakeDir& rhs) const = default;
};

struct CopyFile {
	fs::path from;
	fs::path to;
	
	bool operator==(const CopyFile& rhs) const = default;
};

using FileCommand = std::variant<MakeDir, CopyFile>;

template <typename... Ts>
struct overloads : Ts... { using Ts::operator()...; };

std::ostream& operator<<(std::ostream& out, const FileCommand& command) {
	std::visit(overloads{
		[&](const MakeDir& cmd) { out << "Create " << cmd.dir.string(); },
		[&](const CopyFile& cmd) { out << "Copy " << cmd.from.string() << " to " << cmd.to.string(); }
	}, command);

	return out;
}

using File = fs::path;

struct Directory {
	fs::path path;
	std::vector<Directory> subdirs;
	std::vector<File> files;
};

std::vector<FileCommand> pbGitAdd(File sourceFile, Directory pbg) {
	std::vector<FileCommand> commands;
	
	// Create .pbg if it doesn't exist
	if (pbg.path != ".pbg")
		commands.emplace_back(MakeDir{".pbg"});

	// Check for stage dir
	if (std::ranges::find_if(pbg.subdirs, [](const auto& dir) { return dir.path == ".pbg/stage"; }) == pbg.subdirs.end())
		commands.emplace_back(MakeDir{".pbg/stage"});

	// Copy source to stage
	commands.emplace_back(CopyFile{.from = sourceFile, .to = ".pbg/stage" / sourceFile});

	return commands;	
}

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

TEST_CASE("Add creates .pbg if it doesn't exist") {
	Directory pbg{};
	auto commands = pbGitAdd("test.txt", pbg);
	CHECK(std::get<MakeDir>(commands.front()) == MakeDir{".pbg"});
}

TEST_CASE("Add copies source file to staging dir") {
	Directory pbg{.path = ".pbg", .subdirs = {}, .files = {}};
	auto commands = pbGitAdd("test.txt", pbg);
	CHECK(std::get<CopyFile>(commands.back()) == CopyFile{.from = "test.txt", .to = ".pbg/stage/test.txt"});
}
