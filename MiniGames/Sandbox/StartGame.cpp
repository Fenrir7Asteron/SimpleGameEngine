#define NOMINMAX
#define _USE_MATH_DEFINES

#include "SandboxGame.h"

#include <memory>
#if defined(__INTELLISENSE__) || !defined(USE_CPP20_MODULES)
#	include <vulkan/vulkan_raii.hpp>
#else
import vulkan_hpp;
#endif

#include <cstdlib>
#include <iostream>
#include <stdexcept>

int main()
{
	try
	{
		SandboxGame game("Sandbox");
		game.Init(1280, 1280);
		game.Run();
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}
	
	return EXIT_SUCCESS;
}