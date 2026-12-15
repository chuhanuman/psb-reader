#ifndef BINARY_FILE_INTERPRETER_H
#define BINARY_FILE_INTERPRETER_H

#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

class BinaryFileInterpreter;

class GenericField {
public:
	GenericField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : interpreter(interpreter), parent(parent), absoluteOffset(absoluteOffset), size(0) {}
	
	virtual void printJson(std::ostream& out, std::string prefix) = 0;
	
	virtual bool takeOwnership(long long blockSize);

	bool takeOwnership(long long blockSize, long long offset);
	
	void enableAutomaticOwnership() {automaticOwnership = true;}
	
	void disableAutomaticOwnership() {automaticOwnership = false;}
	
	long long getSize() {return size;}
	
	long long getAbsoluteOffset() {return absoluteOffset;}
	
	GenericField* getParent() {return parent;}
protected:
	void setFailed();
	
	unsigned char readValue(long long offset);
	
	BinaryFileInterpreter* const interpreter;
	GenericField* parent;
	const long long absoluteOffset;
private:
	long long size;
	bool automaticOwnership = false;
};

class GenericStructure : public GenericField {
public:
	GenericStructure(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : GenericField(interpreter, parent, absoluteOffset), curSize(0) {}
	
	void printJson(std::ostream& out, std::string prefix) override;
	
	using GenericField::takeOwnership;
	bool takeOwnership(long long blockSize) override;
	
	void pad(long long blockSize);
	
	template <class FieldType, typename... ConstructorArgs>
	std::shared_ptr<FieldType> addField(std::string name, long long offset, ConstructorArgs&& ... constructorArgs);
	
	template <class FieldType, typename... ConstructorArgs>
	std::shared_ptr<FieldType> addNextField(std::string name, ConstructorArgs&& ... constructorArgs);
	
	template <class FieldType, typename... ConstructorArgs>
	std::shared_ptr<FieldType> addDisconnectedField(std::string name, long long offset, ConstructorArgs&& ... constructorArgs);
	
	template <class FieldType>
	std::shared_ptr<FieldType> getField(std::string name);
	
	std::string getFieldName(long long offset);
protected:
	long long curSize;
private:
	template <class FieldType, typename... ConstructorArgs>
	std::shared_ptr<FieldType> addFieldFull(std::string name, long long offset, bool disconnected, ConstructorArgs&& ... constructorArgs);

	std::unordered_map<std::string, std::shared_ptr<GenericField>> fields;
	std::map<long long, std::string> fieldOffsets;
};

class UnsignedCharField : public GenericField {
public:
	UnsignedCharField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	
	void printJson(std::ostream& out, std::string prefix) override;
	
	unsigned char getValue() {return value;}
private:
	unsigned char value;
};

class BooleanField : public GenericField {
public:
	BooleanField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	
	void printJson(std::ostream& out, std::string prefix) override;
	
	bool getValue() {return value;}
private:
	bool value;
};

class IntField : public GenericField {
public:
	IntField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	
	void printJson(std::ostream& out, std::string prefix) override;
	
	int getValue() {return value;}
private:
	int value;
};

class FloatField : public GenericField {
public:
	FloatField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	
	void printJson(std::ostream& out, std::string prefix) override;
	
	float getValue() {return value;}
private:
	float value;
};

class LongLongField : public GenericField {
public:
	LongLongField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	
	void printJson(std::ostream& out, std::string prefix) override;
	
	long long getValue() {return value;}
private:
	long long value;
};

class StringField : public GenericField {
public:
	StringField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, long long length, bool nullPointerTermination = true);
	
	void printJson(std::ostream& out, std::string prefix) override;
	
	const std::string& getValue() {return value;}
private:
	std::string value;
};

class AbstractPointerField {
public:
	virtual long long getValue() = 0;
	
	void invalidate() {invalid = true;}
protected:
	bool invalid = false;
};

template <class BaseField>
class PointerField : public BaseField, public AbstractPointerField {
public:
	PointerField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, long long pointerOffset = 0);
	
	void printJson(std::ostream& out, std::string prefix) override;
	
	long long getValue() override {return value;}
protected:
	long long value;
};
typedef PointerField<IntField> IntPointerField;
typedef PointerField<LongLongField> LongLongPointerField;

class AbstactArrayField {
public:
	virtual long long getIndex(long long offset) = 0;
};

template <class ElementType>
class ArrayField : public GenericField, AbstactArrayField {
public:
	template <class... ConstructorArgs>
	ArrayField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, unsigned long long numElements, unsigned long long size, ConstructorArgs&& ... constructorArgs);
	
	void printJson(std::ostream& out, std::string prefix) override;
	
	std::shared_ptr<ElementType> getElement(long long index);
	
	long long getIndex(long long offset) override;
	
	long long getArraySize() {return array.size();}
private:
	std::vector<std::shared_ptr<ElementType>> array;
};

class BinaryFileInterpreter {
public:
	BinaryFileInterpreter(std::string filePath);
	
	/**
	 * Return string containing interpretation stats
	 * 
	 * @return string with what proportion of nonzero bytes have been read and what proportion of all bytes have an owner
	 */
	std::string getStatsString();
	
	virtual void printJson(std::ostream& out);
	
	bool getFailed() {return failed;}
	
	long long getFileSize() {return file.size();}
	
	std::string getPath(long long offset);
protected:
	void setFailed() {failed = true;}
	
	GenericStructure fileStructure;
private:
	friend GenericField;
	template <class BaseField>
	friend class PointerField;
	
	struct FileByte {
		unsigned char value;
		GenericField* owner;
		bool read = false;
	};

	bool failed;
	const std::string filePath;
	std::vector<FileByte> file;
};

template <class FieldType, class... ConstructorArgs>
std::shared_ptr<FieldType> GenericStructure::addField(std::string name, long long offset, ConstructorArgs&& ... constructorArgs) {
	return addFieldFull<FieldType>(name, offset, false, std::forward<ConstructorArgs>(constructorArgs)...);
}

template <class FieldType, class... ConstructorArgs>
std::shared_ptr<FieldType> GenericStructure::addNextField(std::string name, ConstructorArgs&& ... constructorArgs) {
	return addField<FieldType>(name, curSize, std::forward<ConstructorArgs>(constructorArgs)...);
}

template <class FieldType, class... ConstructorArgs>
std::shared_ptr<FieldType> GenericStructure::addDisconnectedField(std::string name, long long offset, ConstructorArgs&& ... constructorArgs) {
	return addFieldFull<FieldType>(name, offset, true, std::forward<ConstructorArgs>(constructorArgs)...);
}

template <class FieldType>
std::shared_ptr<FieldType> GenericStructure::getField(std::string name) {
	if (!fields.contains(name)) {
		setFailed();
		return nullptr;
	}
	
	return std::dynamic_pointer_cast<FieldType>(fields.at(name));
}

template <class FieldType, class... ConstructorArgs>
std::shared_ptr<FieldType> GenericStructure::addFieldFull(std::string name, long long offset, bool disconnected, ConstructorArgs&& ... constructorArgs) {
	if (fields.contains(name) || fieldOffsets.contains(offset)) {
		setFailed();
		return nullptr;
	}
	
	fieldOffsets.emplace(offset, name);
	auto field = std::make_shared<FieldType>(interpreter, this, absoluteOffset + offset, std::forward<ConstructorArgs>(constructorArgs)...);
	fields.emplace(name, field);
	
	if (!disconnected && curSize < offset + field->getSize()) {
		curSize = offset + field->getSize();
	}
	
	return field;
}

template <class BaseField>
PointerField<BaseField>::PointerField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, long long pointerOffset) :
	BaseField(interpreter, parent, absoluteOffset) 
{
	if (BaseField::getValue() == 0) {
		value = 0;
	} else {
		value = BaseField::getValue() + pointerOffset;
	}
}

template <class BaseField>
void PointerField<BaseField>::printJson(std::ostream& out, std::string prefix) {
	if (value == 0) {
		out << "\"null pointer\"";
		return;
	}
	
	BinaryFileInterpreter* interpreter = this->interpreter;
	bool validPointer = !invalid && !interpreter->getPath(value).empty();
	
	out << "\"";
	if (!validPointer) {
		out << "invalid ";
	}
	out << "pointer to 0x" << std::hex << value << std::dec; 
	if (validPointer) {
		out << " (" << interpreter->getPath(value) << ")";
	}
	out << "\"";
}

template <class ElementType>
template <class... ConstructorArgs>
ArrayField<ElementType>::ArrayField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, unsigned long long numElements, unsigned long long size, ConstructorArgs&& ... constructorArgs) : GenericField(interpreter, parent, absoluteOffset) {
	takeOwnership(size);
	
	long long curSize = 0;
	array.reserve(numElements);
	for (unsigned long long index = 0; index < numElements; index++) {
		array.push_back(std::make_shared<ElementType>(interpreter, this, absoluteOffset + curSize, std::forward<ConstructorArgs>(constructorArgs)...));
		curSize += array.at(index)->getSize();
	}
}

template <class ElementType>
void ArrayField<ElementType>::printJson(std::ostream& out, std::string prefix) {
	out << "[" << '\n';
	for (unsigned long long index = 0; index < array.size(); index++) {
		out << prefix << '\t';
		array.at(index)->printJson(out, prefix + '\t');
		if (index != array.size() - 1) {
			out << ",";
		}
		out << '\n';
	}
	out << prefix << "]";
}

template <class ElementType>
std::shared_ptr<ElementType> ArrayField<ElementType>::getElement(long long index) {
	if (index < 0 || static_cast<unsigned long long>(index) >= array.size()) {
		setFailed();
		return nullptr;
	}
	
	return array.at(index);
}

template <class ElementType>
long long ArrayField<ElementType>::getIndex(long long offset) {
	if (offset < 0 || offset > getSize()) {
		return -1;
	}
	
	for (unsigned long long index = 0; index < array.size(); index++) {
		std::shared_ptr<ElementType> element = getElement(index);
		if (element == nullptr) {
			break;
		}
		
		if (element->getAbsoluteOffset() <= absoluteOffset + offset && absoluteOffset + offset <= element->getAbsoluteOffset() + element->getSize()) {
			return index;
		}
	}
	return -1;
}

#endif