#include <filesystem>
#include <fstream>
#include <iostream>

#include "PsbInterpreter.h"

int main(int argc, char* argv[]) {
	if (argc < 2) {
		std::cerr << "No file given" << '\n';
		return 1;
	}
	
	std::string path(argv[1]);
	std::vector<std::filesystem::path> files;
	if (std::filesystem::is_directory(path)) {
		for (auto& file : std::filesystem::recursive_directory_iterator(path)) {
			if (!std::filesystem::is_directory(file) && file.path().extension() == ".psb") {
				files.push_back(std::filesystem::absolute(file.path()));
			}
		}
	} else {
		files.push_back(std::filesystem::absolute(path));
	}
	
	if (files.empty()) {
		std::cout << "No files found" << '\n';
		return 0;
	}
	
	std::string outputDirectory = "out";
	if (!std::filesystem::create_directory(outputDirectory)) {
		std::cerr << "WARNING: Output directory already exists" << '\n';
	}
	
	for (auto& file : files) {
		std::string baseFilename = file.stem().string();
		std::string chosenFilename;
		bool validFilenameFound = false;
		int attempts = 0;
		while (!validFilenameFound) {
			chosenFilename = baseFilename + (attempts == 0 ? "" : "_" + std::to_string(attempts));
			if (!std::filesystem::exists(outputDirectory + "/" + chosenFilename + ".json") && !std::filesystem::exists(outputDirectory + "/" + chosenFilename + ".gif")) {
				validFilenameFound = true;
			}
			
			attempts++;
		}
		
		PsbInterpreter psbInterpreter(file.string());
		std::ofstream jsonout(outputDirectory + "/" + chosenFilename + ".json");
		psbInterpreter.printJson(jsonout);
		jsonout.close();
		
		if (psbInterpreter.getFailed()) {
			std::cerr << "ERROR: Failed to fully read " << file.string() << " and output may be missing information." << '\n';
		}
		
		std::cout << psbInterpreter.getStatsString() << '\n';
		
		if (!psbInterpreter.getFailed()) {
			//TODO: try to make gif
		}
	}
	
	return 0;
}