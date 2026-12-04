#pragma once
#include <vector>
#include <string>

class FileReader
{
public:
	static std::vector<char> ReadFile(const std::string& filename);
};