#include <algorithm>
#include <charconv>
#include <climits>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <system_error>

#include "BinaryFileInterpreter.h"

bool GenericField::takeOwnership(long long blockSize) {
	return takeOwnership(blockSize, size);
}

bool GenericField::takeOwnership(long long blockSize, long long offset) {
	if (offset > size) {
		takeOwnership(offset - size, size);
	}
	
	long long startIndex = absoluteOffset + offset;
	if (startIndex < 0) {
		setFailed();
		return false;
	}
	
	for (long long index = startIndex; index < startIndex + blockSize; index++) {
		if (static_cast<unsigned long long>(index) >= interpreter->file.size()) {
			setFailed();
			return false;
		}
		
		BinaryFileInterpreter::FileByte& byte = interpreter->file.at(index);
		if (byte.owner != parent && byte.owner != this) {
			if (parent == nullptr || !parent->automaticOwnership || !parent->takeOwnership(1, index - parent->absoluteOffset)) {
				setFailed();
				return false;
			}
		}
		
		byte.owner = this;
		if (size < index - absoluteOffset + 1) {
			size = index - absoluteOffset + 1;
		}
	}
	
	return true;
}

void GenericField::setFailed() {
	interpreter->setFailed();
}

unsigned char GenericField::readValue(long long offset) {
	if (static_cast<unsigned long long>(absoluteOffset + offset) >= interpreter->file.size() || absoluteOffset + offset < 0) {
		setFailed();
		return 0xff;
	}
		
	BinaryFileInterpreter::FileByte& byte = interpreter->file.at(absoluteOffset + offset);
	if (byte.owner != this) {
		setFailed();
		return 0xff;
	}
	
	byte.read = true;
	return byte.value;
}

void GenericStructure::printJson(std::ostream& out, std::string prefix) {
	out << "{" << '\n';
	unsigned long long index = 0;
	for (const auto& [offset, name] : fieldOffsets) {
		out << prefix << '\t' << "\"0x" << std::hex << offset << std::dec << "-" << name << "\": ";
		fields.at(name)->printJson(out, prefix + '\t');
		if (index != fieldOffsets.size() - 1) {
			out << ",";
		}
		out << '\n';
		index++;
	}
	out << prefix << "}";
}

bool GenericStructure::takeOwnership(long long blockSize) {
	return takeOwnership(blockSize, curSize);
}

void GenericStructure::pad(long long blockSize) {
	if (blockSize != 0 && curSize % blockSize != 0) {
		curSize += blockSize - (curSize % blockSize);
		if (curSize > getSize()) {
			takeOwnership(curSize - getSize());
		}
	}
}

std::string GenericStructure::getFieldName(long long offset) {
	if (!fieldOffsets.contains(offset)) {
		setFailed();
		return "";
	}
	
	return fieldOffsets.at(offset);
}

UnsignedCharField::UnsignedCharField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	GenericField(interpreter, parent, absoluteOffset) 
{
	takeOwnership(1);
	value = readValue(0);
}

void UnsignedCharField::printJson(std::ostream& out, std::string prefix) {
	out << "\"0x" << std::hex << static_cast<int>(value) << std::dec << "\"";
}

BooleanField::BooleanField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	GenericField(interpreter, parent, absoluteOffset) 
{
	takeOwnership(1);
	unsigned char c = readValue(0);
	if (c == 0) {
		value = false;
	} else {
		value = true;
		if (c != 1) {
			setFailed();
		}
	}
}

void BooleanField::printJson(std::ostream& out, std::string prefix) {
	out << (value ? "true" : "false");
}

IntField::IntField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	GenericField(interpreter, parent, absoluteOffset) 
{
	takeOwnership(4);
	
	value = readValue(0) | 
			readValue(1) << 8 | 
			readValue(2) << 16 | 
			(readValue(3) & ~(1 << 7)) << 24;
	if (readValue(3) & (1 << 7)) {
		value += INT_MIN;
	}
}

void IntField::printJson(std::ostream& out, std::string prefix) {
	out << value;
}

FloatField::FloatField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	GenericField(interpreter, parent, absoluteOffset) 
{
	takeOwnership(4);
	
	long long exponent = readValue(2) >> 7 |
				   (readValue(3) & ~(1 << 7)) << 1;
	double fraction = (readValue(0) |
					   readValue(1) << 8 |
					   (readValue(2) & ~(1 << 7)) << 16) * std::pow(2, -23);
	if (exponent == 0) {
		value = fraction * std::pow(2, -126);
	} else if (exponent == 0xff) {
		value = (fraction == 0) ? INFINITY : NAN;
	} else {
		value = (1 + fraction) * std::pow(2, exponent - 127);
	}
	
	if (readValue(3) & (1 << 7)) {
		value *= -1;
	}
}

void FloatField::printJson(std::ostream& out, std::string prefix) {
	const int bufferSize = 64;
	char buffer[bufferSize];
	std::to_chars_result result = std::to_chars(buffer, buffer + bufferSize, value, std::chars_format::fixed);
	
	if (result.ec != std::errc::value_too_large) {
		out.write(buffer, result.ptr - buffer);
	} else {
		setFailed();
		out << value;
	}
}

LongLongField::LongLongField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	GenericField(interpreter, parent, absoluteOffset) 
{
	takeOwnership(8);
	
	value = static_cast<long long>(readValue(0)) | 
			static_cast<long long>(readValue(1)) << 8 | 
			static_cast<long long>(readValue(2)) << 0x10 | 
			static_cast<long long>(readValue(3)) << 0x18 | 
			static_cast<long long>(readValue(4)) << 0x20 | 
			static_cast<long long>(readValue(5)) << 0x28 | 
			static_cast<long long>(readValue(6)) << 0x30 | 
			static_cast<long long>(readValue(7) & ~(1 << 7)) << 0x38;
	if (readValue(7) & (1 << 7)) {
		value += LLONG_MIN;
	}
}

void LongLongField::printJson(std::ostream& out, std::string prefix) {
	out << value;
}

StringField::StringField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, long long length, bool nullPointerTermination) :
	GenericField(interpreter, parent, absoluteOffset)
{
	takeOwnership(length);
	
	for (long long index = 0; index < length; index++) {
		unsigned char c = readValue(index);
		if (nullPointerTermination && c == 0) {
			break;
		}
		
		value.push_back(c);
	}
}

void StringField::printJson(std::ostream& out, std::string prefix) {
	out << "\"";
	for (unsigned char c : value) {
		if (c == '\"') {
			out << "\\\"";
		} else if (c == '\\') {
			out << "\\\\";
		} else if (32 <= c && c <= 126) {
			out << c;
		} else if (c < 0x10) {
			out << "\\u000" << std::hex << static_cast<int>(c) << std::dec;
		} else {
			out << "\\u00" << std::hex << static_cast<int>(c) << std::dec;
		}
	}
	out << "\"";
}

BinaryFileInterpreter::BinaryFileInterpreter(std::string filePath) : fileStructure(this, nullptr, 0), failed(false), filePath(filePath) {
	std::ifstream fin(filePath, std::ios::in | std::ios::binary);
	long long fileSize = std::filesystem::file_size(filePath);
	file.reserve(fileSize);
	for (long long index = 0; index < fileSize; index++) {
		char value;
		fin.read(&value, 1);
		
		if (fin.fail()) {
			setFailed();
			break;
		}
		
		file.emplace_back(value, &fileStructure);
	}
	fin.close();
}

std::string BinaryFileInterpreter::getStatsString() {
	std::stringstream debug;
	long long numRead = 0, numOwned = 0;
	long long totalNonzero = 0, total = 0;
	for (FileByte& byte : file) {
		total++;
		if (byte.owner != &fileStructure) {
			numOwned++;
		} else {
			debug << "unowned byte at 0x" << std::hex << total << std::dec << '\n';
		}
		
		if (byte.value != 0) {
			totalNonzero++;
			if (byte.read) {
				numRead++;
			} else {
				debug << "unread nonzero byte at 0x" << std::hex << total << std::dec << '\n';
			}
		}
	}
	
	return filePath + " - " + std::to_string(numRead) + " out of " + std::to_string(totalNonzero) + " nonzero bytes read, " + std::to_string(numOwned) + " out of " + std::to_string(total) + " bytes owned";
}

void BinaryFileInterpreter::printJson(std::ostream& out) {
	out << "{" << '\n';
	out << '\t' << "\"filePath\": " << std::quoted(filePath) << "," << '\n';
	out << '\t' << "\"fileStructure\": ";
	fileStructure.printJson(out, "\t");
	out << '\n';
	out << "}" << '\n';
}

std::string BinaryFileInterpreter::getPath(long long offset) {
	if (offset < 0 || static_cast<unsigned long long>(offset) >= file.size()) {
		setFailed();
		return "";
	}
	
	GenericField* owner = file.at(offset).owner;
	if (owner == nullptr || owner->getAbsoluteOffset() != offset) {
		setFailed();
		return "";
	}
	
	GenericField* curField = owner;
	std::string path;
	while (curField != &fileStructure) {
		if (curField->getParent() == nullptr) {
			setFailed();
			return "";
		}
		
		//Assume the offset refers to the highest level
		if (curField->getParent()->getAbsoluteOffset() == offset) {
			curField = curField->getParent();
			continue;
		}
		
		long long curOffset = curField->getAbsoluteOffset() - curField->getParent()->getAbsoluteOffset();
		std::string pathAddition;
		if (GenericStructure* parent = dynamic_cast<GenericStructure*>(curField->getParent())) {
			if (parent->getFieldName(curOffset).empty()) {
				setFailed();
				return "";
			}
			
			pathAddition = "." + parent->getFieldName(curOffset);
		} else if (AbstactArrayField* parent = dynamic_cast<AbstactArrayField*>(curField->getParent())) {
			long long index = parent->getIndex(curOffset);
			if (index == -1) {
				setFailed();
				return "";
			}
			
			pathAddition = "[" + std::to_string(index) + "]";
		} else {
			setFailed();
			return "";
		}
		
		path = pathAddition + path;
		curField = curField->getParent();
	}
	
	return "fileStructure" + path;
}

