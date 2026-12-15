#ifndef PSB_INTERPRETER_H
#define PSB_INTERPRETER_H

#include <memory>
#include <string>
#include <vector>

#include "BasicForkTypes.h"
#include "BinaryFileInterpreter.h"

class PsbInterpreter : public BinaryFileInterpreter {
public:
	PsbInterpreter(std::string filePath);
private:
	class FileHeader : public GenericStructure {
	public:
		FileHeader(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	};
	
	class PsbNode : public GenericStructure {
	public:
		PsbNode(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	private:
		enum ChildType {
			EmitterParams,
			Timeline,
			SubeffectPlacement,
			EmitterVarianceParams,
			PsbExtraNode,
			Invalid
		};
		
		class ChildTypeField : public GenericField {
		public:
			ChildTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
			void printJson(std::ostream& out, std::string prefix) override;
		
			ChildType getValue() {return value;}
		private:
			ChildType value;
		};
	};
	
	class EmitterParams : public GenericStructure {
	public:
		EmitterParams(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, GenericStructure* keyframe = nullptr);
	};
	
	class ForcePoint : public GenericStructure {
	public:
		ForcePoint(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	};
	
	class CustomData : public GenericStructure {
	public:
		CustomData(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, long long size);
	private:
		class Node : public GenericStructure {
		public:
			Node(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
		};
		
		enum PayloadType {
			Header,
			Type0xa,
			Invalid
		};
		
		class PayloadTypeField : public IntField {
		public:
			PayloadTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
			void printJson(std::ostream& out, std::string prefix) override;
		
			PayloadType getValue() {return value;}
		private:
			PayloadType value;
		};
		
		class StructHeader : public GenericStructure {
		public:
			StructHeader(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
		};
		
		class PayloadType0xa : public GenericStructure {
		public:
			PayloadType0xa(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
		};
	};
	
	class ResourceRef : public GenericStructure {
	public:
		ResourceRef(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, bool subemitter = false);
	};
	
	class Path : public GenericStructure {
	public:
		Path(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, long long pointerOffset);
	};
	
	class TriangleStripParams : public GenericStructure {
	public:
		TriangleStripParams(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	};
	
	class Timeline : public GenericStructure {
	public:
		Timeline(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, long long size);
	};
	
	class Keyframe : public GenericStructure {
	public:
		Keyframe(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, BezierOptions bezierOptions, bool hasSplinePoints);
	};
	
	class SplinePoints : public GenericStructure {
	public:
		SplinePoints(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, long long size, BezierOptions bezierOptions, long long numForcePoints);
	};
	
	class Event : public GenericStructure {
	public:
		Event(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	};
	
	class SubeffectPlacement : public GenericStructure {
	public:
		SubeffectPlacement(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	};
	
	class EmitterVarianceParams : public GenericStructure {
	public:
		EmitterVarianceParams(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	};
	
	class PsbExtraNode : public GenericStructure {
	public:
		PsbExtraNode(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	private:
		enum ChildType {
			StartFlags,
			TextureScroll,
			SubemitterIndices,
			Type0x3,
			End,
			Invalid
		};
		
		class ChildTypeField : public IntField {
		public:
			ChildTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
			void printJson(std::ostream& out, std::string prefix) override;
		
			ChildType getValue() {return value;}
		private:
			ChildType value;
		};
	};
	
	std::shared_ptr<AbstractPointerField> addPointerField(GenericStructure* structure, std::string name, long long pointerOffset);
	
	std::shared_ptr<AbstractPointerField> addPointerField(GenericStructure* structure, std::string name);
	
	void addPsbNode(long long absoluteOffset);
	
	void addPsbExtraNode(long long absoluteOffset);
	
	bool useLongLongPointers;
	bool extendedEmitterParams;
	long long numPsbNodes = 0;
	long long numPsbExtraNodes = 0;
};

#endif