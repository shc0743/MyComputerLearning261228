#include <iostream>
#include <fstream>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <libbase.h>
#include <libalu8.h>

static void add64(int64_t* acc, int64_t value) {
	bool opAdd[3] = { false, false, false };
	bool a[8], b[8], y[8];
	bool cin = false;
	uint64_t x = (uint64_t)*acc, v = (uint64_t)value, out = 0;
	for (int byte = 0; byte < 8; ++byte) {
		for (int i = 0; i < 8; ++i) {
			a[i] = ((x >> (byte * 8 + i)) & 1u) != 0u;
			b[i] = ((v >> (byte * 8 + i)) & 1u) != 0u;
		}
		bool z = false, c = false;
		ALU8(a, b, opAdd, cin, y, &z, &c);
		for (int i = 0; i < 8; ++i) {
			if (y[i]) out |= (uint64_t)1 << (byte * 8 + i);
		}
		cin = c;
	}
	*acc = (int64_t)out;
}

int main(int argc, char** argv) {
	if (argc > 1 && argv[1] == std::string("--help")) {
		std::cout << "Usage: app <command_file> <memory_file>\n";
		return 1;
	}

	void* hComputer = Computer_CreateInstance(ComputerConfiguration{
		.InstalledMemorySize = 268435456,
	});
	if (!hComputer) {
		fputs("Fatal Error: Cannot create computer instance", stderr);
		return -1;
	}

	{
		std::vector<int64_t> dataMemory, commandMemory; int64_t retCode = 0;
		if (argc < 3) {
			puts("Calculator: Input a bunch of numbers and I will add them");
			std::vector<int64_t> numbers;
			int64_t x = 0;
			while (std::cin >> x) numbers.push_back(x);
			for (auto& i : numbers) {
				dataMemory.push_back(i); commandMemory.push_back(1);
			}
			dataMemory.push_back(0); commandMemory.push_back(2);
		}
		else {
			std::ifstream fp; int64_t buffer = 0;
			fp.open(argv[1], std::ios::in | std::ios::binary);
			if (!fp) {
				std::cerr << "Fatal runtime error: Cannot load command file\n";
				goto end_all;
			}
			while (fp.read((char*)&buffer, 8)) {
				commandMemory.push_back(buffer);
			}
			fp.close();
			fp.open(argv[2], std::ios::in | std::ios::binary);
			if (!fp) {
				std::cerr << "Fatal runtime error: Cannot load memory file\n";
				goto end_all;
			}
			while (fp.read((char*)&buffer, 8)) {
				dataMemory.push_back(buffer);
			}
			fp.close();
		}

		{
			int64_t s = 0;
			for (size_t i = 0, l = (std::min)(commandMemory.size(), dataMemory.size()); i < l; ++i) {
				auto command = commandMemory[i];
				auto data = dataMemory[i];
				switch (command) {
				case 1:
					add64(&s, data);
					break;
				case 2:
					retCode = data;
					goto end_program;
				default:
					std::cerr << "Fatal software exception: Illegal instruction: Invalid command " << data << "\n";
					goto end_all;
				}
			}
		end_program:
			std::cout << "Program ended with exit code " << retCode <<
				"\nThe numbers sum is " << s << "\n";
		}
	end_all:
		std::cout << "Press Enter to continue... ";
		getchar();
	}

	Computer_DestroyInstance(hComputer);
	return 0;
}
