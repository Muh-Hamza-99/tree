#include <filesystem>
#include <iostream>
#include <optional>
#include <span>
#include <variant>
#include <vector>
#include <string>

// │
//
// └
//
// ─
//
// ├

namespace fs = std::filesystem;

struct PrintOptions {
	std::optional<size_t> max_depth {};
	fs::path dir { fs::current_path() };
};

static constexpr std::string_view PATH_ARGUMENT_BEGIN { "--path=" };

PrintOptions create_print_options(std::span<char*> arguments) {
	PrintOptions print_options {};

	size_t i { 1 };
	while (i < arguments.size()) {
		std::string argument { arguments[i] };
		i++;

		if (argument == "-L") {
			if (arguments.size() == i) {
				std::cerr << "wrong usecase of -L. number argument required after -L" << std::endl;
				continue;
			}

			std::string number { arguments[i] };
			i++;
			
			try {
				print_options.max_depth = std::stoul(argument);
			} catch (...) {
				std::cerr << "wrong usecase of -L. an integer should be placed after -L" << std::endl;
			}
		} else if (argument.starts_with(PATH_ARGUMENT_BEGIN)) {
			fs::path path { argument.substr(PATH_ARGUMENT_BEGIN.size()) };
			if (!fs::exists(path)) {
				std::cerr << "wrong usecase of --path. provide valid path after --path=" << std::endl;
				continue;
			}

			print_options.dir = path;
		}
	}
	return print_options;
}

struct File {
	fs::path path;
};

struct Directory {
	fs::path path;
};

struct Root {
	fs::path path;
};


using PrintableFileObject = std::variant<File, Directory, Root>;

class FileObjectPrinter {
public:
	void operator()(const File& file) {
		std::cout << file.path.filename() << std::endl;
	}

	void operator()(const Directory& directory) {
		std::cout << directory.path.filename() << std::endl;
		print_children(directory.path);
	}

	void operator()(const Root& root) {
		std::cout << "." << std::endl;
		print_children(root.path);
	}
private:
	void print_prefix(bool is_last) {
		for (bool has_more_siblings : m_stack) {
			if (has_more_siblings) {
				std::cout << "|   ";
			} else {
				std::cout << "    ";
			}
		}

		std::cout << (is_last ? "└─" : "├─");
	}

	void print_children(const fs::path& path) {
		std::vector<fs::path> children {};
		for (const auto& child : fs::directory_iterator(path)) {
			children.push_back(child);
		}

		for (size_t i {}; i < children.size(); i++) {
			bool is_last { i + 1 == children.size() };
			print_prefix(is_last);

			m_stack.push_back(!is_last);
			std::visit(*this, create_printable(children[i]));
			m_stack.pop_back();
		}
	}

	PrintableFileObject create_printable(const fs::path& path) {
		if (fs::is_directory(path)) {
			return Directory { path };
		}
		return File { path };
	}

private:
	std::vector<bool> m_stack {};
};

int main(int argc, char** argv) {
	auto print_options { create_print_options({ argv, static_cast<size_t>(argc) }) };
	
	std::cout << "---OPTIONS---" << std::endl;
	std::cout << "dir: " << print_options.dir.filename() << std::endl;
	std::cout << "max_depth: " << (print_options.max_depth.has_value() ? std::to_string(*print_options.max_depth)  : "infinite") << std::endl;

	std::visit(FileObjectPrinter {}, PrintableFileObject { Root { print_options.dir } }); 

	return 0;
}
