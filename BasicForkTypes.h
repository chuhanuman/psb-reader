#ifndef BASIC_TYPES_H
#define BASIC_TYPES_H

#include "BinaryFileInterpreter.h"

struct Point2F {
	float x;
	float y;
};

class Point2FField : public GenericStructure {
public:
	Point2FField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	
	void printJson(std::ostream& out, std::string prefix) override;
	
	Point2F getValue() {return value;}
private:
	Point2F value;
};

struct Point3F {
	float x;
	float y;
	float z;
};

class Point3FField : public GenericStructure {
public:
	Point3FField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	
	void printJson(std::ostream& out, std::string prefix) override;
	
	Point3F getValue() {return value;}
private:
	Point3F value;
};

struct Rect {
	float minX;
	float minY;
	float maxX;
	float maxY;
};

class RectField : public GenericStructure {
public:
	RectField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	
	void printJson(std::ostream& out, std::string prefix) override;
	
	Rect getValue() {return value;}
private:
	Rect value;
};

struct Transform {
	float matrix[4][4];
};

class TransformField : public GenericStructure {
public:
	TransformField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	
	void printJson(std::ostream& out, std::string prefix) override;
	
	Transform getValue() {return value;}
private:
	Transform value;
};

struct Color {
	float red;
	float green;
	float blue;
	float alpha;
};

class ColorField : public GenericStructure {
public:
	ColorField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	
	void printJson(std::ostream& out, std::string prefix) override;
	
	Color getValue() {return value;}
private:
	Color value;
};

struct BezierOptions {
	bool coneMagnitude;
	bool accelerationScale;
	bool spawnAreaParams;
	bool emissionRate;
	bool lifetime;
	bool initialAngularVelocity;
	bool velocityFeedbackScale;
	bool maxParticles;
	bool rotationDeg;
	bool baseScale;
	bool colorScale;
	bool forcePointPosition;
	bool forcePointScale;
};

class BezierOptionsField : public GenericStructure {
public:
	BezierOptionsField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	
	BezierOptions getValue() {return value;}
private:
	BezierOptions value;
};

enum class TimelineFlags {
	Loop = 0x1,
	Flag0x2 = 0x2,
	Flag0x4 = 0x4,
	Flag0x8 = 0x8,
	Flag0x10 = 0x10,
	Flag0x20 = 0x20,
	Flag0x40 = 0x40,
	Flag0x80 = 0x80,
	LerpConeMagnitude = 0x100,
	LerpAccelerationScale = 0x200,
	LerpSpawnAreaParams = 0x400,
	LerpEmissionRate = 0x800,
	LerpLifetime = 0x1000,
	LerpInitialAngularVelocity = 0x2000,
	LerpVelocityFeedbackScale = 0x4000,
	LerpMaxParticles = 0x8000,
	LerpRotationDeg = 0x10000,
	LerpBaseScale = 0x20000,
	LerpColorScale = 0x40000,
	LerpForcePointPosition = 0x80000,
	LerpForcePointScale = 0x100000,
	Flag0x200000 = 0x200000,
	Flag0x400000 = 0x400000,
	Flag0x800000 = 0x800000,
	EnableBezierCurve = 0x1000000
};

class TimelineFlagsField : public IntField {
public:
	TimelineFlagsField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : IntField(interpreter, parent, absoluteOffset) {}
	void printJson(std::ostream& out, std::string prefix) override;
};

enum class EmitterParamsFlags : unsigned int {
	RandomStartingResource = 0x1,
	AnimateResource = 0x2,
	AnimationRandomStart = 0x4,
	YZXBasis = 0x8,
	XZYBasis = 0x10,
	XYZBasis = 0x20,
	EmitterBasis = 0x40,
	Flag0x80 = 0x80,
	ParticleFollowPath = 0x100,
	EmitterFollowPath = 0x200,
	OrbitPath = 0x400,
	OrbitTangent = 0x800,
	OrbitX = 0x1000,
	OrbitY = 0x2000,
	OrbitZ = 0x4000,
	PathSpawn = 0x8000,
	Subemitter = 0x10000,
	ParticleFollowEmitter = 0x20000,
	DisableLoopResource = 0x40000,
	FaceOppositeEmitterBasis = 0x80000,
	LoopAge = 0x100000,
	ClockwiseAngularVelocity = 0x200000,
	CounterClockwiseAngularVelocity = 0x400000,
	EmitterXVerticalBasis = 0x800000,
	EmitterZVerticalBasis = 0x1000000,
	EmitterYVerticalBasis = 0x2000000,
	VelocityVerticalBasis = 0x4000000,
	ForceParticleParallelogramDiagonals = 0x8000000,
	ClampAge = 0x10000000,
	DisableAging = 0x20000000,
	ForceTriangleStrip = 0x40000000,
	DisableEmissionReduction = 0x80000000
};

class EmitterParamsFlagsField : public IntField {
public:
	EmitterParamsFlagsField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : IntField(interpreter, parent, absoluteOffset) {}
	void printJson(std::ostream& out, std::string prefix) override;
};

enum class PathFlags {
	EnablePathWithOffset = 0x1,
	EnablePathWithoutOffset = 0x2,
	ProgressUsesPointUnits = 0x4
};

class PathFlagsField : public IntField {
public:
	PathFlagsField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : IntField(interpreter, parent, absoluteOffset) {}
	void printJson(std::ostream& out, std::string prefix) override;
};

enum class MiscEmitterFlags {
	StaticScale = 0x1,
	ZeroInitialAngularVelocity = 0x2,
	EnableTriangleStripParams = 0x4,
	BasicAliveChecks = 0x8,
	DisableSpawnWhenStatic = 0x10,
	PerEmitterPool = 0x20,
	RandomizeVariance = 0x40,
	DisableLoopPath = 0x80,
	Flag0x100 = 0x100,
	EnableTextureScroll = 0x200
};

class MiscEmitterFlagsField : public IntField {
public:
	MiscEmitterFlagsField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : IntField(interpreter, parent, absoluteOffset) {}
	void printJson(std::ostream& out, std::string prefix) override;
};

enum class InitialAngularVelocityFlags : unsigned int {
	Flag0x1 = 0x1,
	Flag0x2 = 0x2,
	Flag0x4 = 0x4,
	Flag0x8 = 0x8,
	Flag0x10 = 0x10,
	Flag0x20 = 0x20,
	Flag0x40 = 0x40,
	Flag0x80 = 0x80,
	Flag0x100 = 0x100,
	Flag0x200 = 0x200,
	Flag0x400 = 0x400,
	Flag0x800 = 0x800,
	Flag0x1000 = 0x1000,
	Flag0x2000 = 0x2000
};

class InitialAngularVelocityFlagsField : public IntField {
public:
	InitialAngularVelocityFlagsField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : IntField(interpreter, parent, absoluteOffset) {}
	void printJson(std::ostream& out, std::string prefix) override;
};

enum class EmitterFlags {
	Paused = 0x1,
	Active = 0x2,
	Flag0x4 = 0x4,
	SpawnsDisabled = 0x8,
	DestroyWhenEmpty = 0x10,
	Subemitter = 0x20,
	StartDelay = 0x40,
	CustomSpawn = 0x80,
	StaggerSpawn = 0x100,
	SimulateParticles = 0x200,
	Flag0x400 = 0x400,
	AliveWhenUnpaused = 0x800,
	AliveWhenSpawnsEnabled = 0x1000,
	AliveWhenParticles = 0x2000,
	AliveWhenTimelineUnfinished = 0x4000,
	Flag0x8000 = 0x8000,
	SkipNextSpawn = 0x10000,
	NextSpawnSkipped = 0x20000,
	QueueInitialSpawn = 0x40000,
	Flag0x80000 = 0x80000,
	Flag0x100000 = 0x100000
};

class EmitterFlagsField : public IntField {
public:
	EmitterFlagsField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : IntField(interpreter, parent, absoluteOffset) {}
	void printJson(std::ostream& out, std::string prefix) override;
};

enum class SpawnType {
	BoxPositionConeVelocity0x0,
	EllipsoidSurface,
	ConeSurfacePositionConeVelocity,
	CylinderSurface,
	BoxPositionConeVelocity0x4,
	Ellipsoid,
	ConePositionConeVelocity,
	Cylinder,
	OriginPositionConeVelocity,
	CustomSpawn,
	SphereSectorSurface,
	SphereSector,
	Invalid
};

class SpawnTypeField : public UnsignedCharField {
public:
	SpawnTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	void printJson(std::ostream& out, std::string prefix) override;

	SpawnType getValue() {return value;}
private:
	SpawnType value;
};

enum class RenderType {
	ParticleParallelogramSpans,
	ParticleParallelogramDiagonals,
	TriangleStrip,
	ParticleTriangle,
	Triangle,
	Invalid
};

class RenderTypeField : public UnsignedCharField {
public:
	RenderTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	void printJson(std::ostream& out, std::string prefix) override;

	RenderType getValue() {return value;}
private:
	RenderType value;
};

enum class ForceType {
	Push,
	Pull,
	RandomJitter,
	Constant,
	Invalid
};

class ForceTypeField : public FloatField {
public:
	ForceTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	void printJson(std::ostream& out, std::string prefix) override;

	ForceType getValue() {return value;}
private:
	ForceType value;
};

enum class ResourceType {
	Type0x1,
	Type0x2,
	Type0x3,
	Type0x4,
	Invalid
};

class ResourceTypeField : public IntField {
public:
	ResourceTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	void printJson(std::ostream& out, std::string prefix) override;

	ResourceType getValue() {return value;}
private:
	ResourceType value;
};

enum class EventType {
	Type0x1000001,
	Type0x1000002,
	Type0x1000003,
	Type0x1000004,
	Type0x1000005,
	Type0x1000006,
	SetLoopTimeline,
	ResetTimeline,
	Type0x1000009,
	ActivateEmitter,
	DisableEmitterSpawns,
	Type0x100000c,
	RestartEmitter,
	PauseEmitter,
	DisableEmitterParticles,
	Type0x1000010,
	Invalid
};

class EventTypeField : public IntField {
public:
	EventTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset);
	void printJson(std::ostream& out, std::string prefix) override;

	EventType getValue() {return value;}
private:
	EventType value;
};


#endif