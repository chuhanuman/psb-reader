#include <cmath>

#include "BasicForkTypes.h"

Point2FField::Point2FField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(8);
	auto x = addNextField<FloatField>("x");
	auto y = addNextField<FloatField>("y");
	
	value = {(x != nullptr) ? x->getValue() : NAN, (y != nullptr) ? y->getValue() : NAN};
}

void Point2FField::printJson(std::ostream& out, std::string prefix) {
	auto x = getField<FloatField>("x");
	auto y = getField<FloatField>("y");
	
	out << "\"(";
	if (x != nullptr) {
		x->printJson(out, prefix);
	} else {
		out << value.x;
	}
	out << ", ";
	if (y != nullptr) {
		y->printJson(out, prefix);
	} else {
		out << value.y;
	}
	out << ")\"";
}

Point3FField::Point3FField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(0xc);
	auto x = addNextField<FloatField>("x");
	auto y = addNextField<FloatField>("y");
	auto z = addNextField<FloatField>("z");
	
	value = {(x != nullptr) ? x->getValue() : NAN, (y != nullptr) ? y->getValue() : NAN, (z != nullptr) ? z->getValue() : NAN};
}

void Point3FField::printJson(std::ostream& out, std::string prefix) {
	auto x = getField<FloatField>("x");
	auto y = getField<FloatField>("y");
	auto z = getField<FloatField>("z");
	
	out << "\"(";
	if (x != nullptr) {
		x->printJson(out, prefix);
	} else {
		out << value.x;
	}
	out << ", ";
	if (y != nullptr) {
		y->printJson(out, prefix);
	} else {
		out << value.y;
	}
	out << ", ";
	if (z != nullptr) {
		z->printJson(out, prefix);
	} else {
		out << value.z;
	}
	out << ")\"";
}

RectField::RectField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(0x10);
	auto minX = addNextField<FloatField>("minX");
	auto minY = addNextField<FloatField>("minY");
	auto maxX = addNextField<FloatField>("maxX");
	auto maxY = addNextField<FloatField>("maxY");
	
	value = {
		(minX != nullptr) ? minX->getValue() : NAN, 
		(minY != nullptr) ? minY->getValue() : NAN,
		(maxX != nullptr) ? maxX->getValue() : NAN,
		(maxY != nullptr) ? maxY->getValue() : NAN
	};
}

void RectField::printJson(std::ostream& out, std::string prefix) {
	auto minX = getField<FloatField>("minX");
	auto minY = getField<FloatField>("minY");
	auto maxX = getField<FloatField>("maxX");
	auto maxY = getField<FloatField>("maxY");
	
	out << "\"(";
	if (minX != nullptr) {
		minX->printJson(out, prefix);
	} else {
		out << value.minX;
	}
	out << ", ";
	if (minY != nullptr) {
		minY->printJson(out, prefix);
	} else {
		out << value.minY;
	}
	out << ", ";
	if (maxX != nullptr) {
		maxX->printJson(out, prefix);
	} else {
		out << value.maxX;
	}
	out << ", ";
	if (maxY != nullptr) {
		maxY->printJson(out, prefix);
	} else {
		out << value.maxY;
	}
	out << ")\"";
}

TransformField::TransformField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(0x40);
	for (long long row = 0; row < 4; row++) {
		for (long long column = 0; column < 4; column++) {
			auto curFloat = addNextField<FloatField>(std::to_string(row) + std::to_string(column));
			value.matrix[row][column] = (curFloat != nullptr) ? curFloat->getValue() : NAN;
		}
	}
}

void TransformField::printJson(std::ostream& out, std::string prefix) {
	out << "[" << '\n';
	for (long long row = 0; row < 4; row++) {
		out << prefix << '\t';
		for (long long column = 0; column < 4; column++) {
			auto curFloat = getField<FloatField>(std::to_string(row) + std::to_string(column));
			if (curFloat != nullptr) {
				curFloat->printJson(out, prefix);
			} else {
				out << value.matrix[row][column];
			}
			
			if (column < 3) {
				out << ", ";
			}
		}
		if (row < 3) {
			out << ",";
		}
		out << '\n';
	}
	out << prefix << "]";
}

ColorField::ColorField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(0x10);
	auto red = addNextField<FloatField>("red");
	auto green = addNextField<FloatField>("green");
	auto blue = addNextField<FloatField>("blue");
	auto alpha = addNextField<FloatField>("alpha");
	
	value = {
		(red != nullptr) ? red->getValue() : NAN, 
		(green != nullptr) ? green->getValue() : NAN,
		(blue != nullptr) ? blue->getValue() : NAN,
		(alpha != nullptr) ? alpha->getValue() : NAN
	};
}

void ColorField::printJson(std::ostream& out, std::string prefix) {
	if (0 <= value.red && value.red <= 1 && 0 <= value.green && value.green <= 1 && 0 <= value.blue && value.blue <= 1 && 0 <= value.alpha && value.alpha <= 1) {
		out << "\"#" << std::hex;
		
		long long colorCode = std::lround(value.red * 255);
		if (colorCode < 16) {
			out << 0;
		}
		out << colorCode;
		
		colorCode = std::lround(value.green * 255);
		if (colorCode < 16) {
			out << 0;
		}
		out << colorCode;
		
		colorCode = std::lround(value.blue * 255);
		if (colorCode < 16) {
			out << 0;
		}
		out << colorCode;
		
		colorCode = std::lround(value.alpha * 255);
		if (colorCode < 16) {
			out << 0;
		}
		out << colorCode;
		
		out << std::dec << "\"";
	} else {
		GenericStructure::printJson(out, prefix);
	}
}

BezierOptionsField::BezierOptionsField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(0x34);
	auto coneMagnitude = addNextField<BooleanField>("coneMagnitude");
	pad(4);
	auto accelerationScale = addNextField<BooleanField>("accelerationScale");
	pad(4);
	auto spawnAreaParams = addNextField<BooleanField>("spawnAreaParams");
	pad(4);
	auto emissionRate = addNextField<BooleanField>("emissionRate");
	pad(4);
	auto lifetime = addNextField<BooleanField>("lifetime");
	pad(4);
	auto initialAngularVelocity = addNextField<BooleanField>("initialAngularVelocity");
	pad(4);
	auto velocityFeedbackScale = addNextField<BooleanField>("velocityFeedbackScale");
	pad(4);
	auto maxParticles = addNextField<BooleanField>("maxParticles");
	pad(4);
	auto rotationDeg = addNextField<BooleanField>("rotationDeg");
	pad(4);
	auto baseScale = addNextField<BooleanField>("baseScale");
	pad(4);
	auto colorScale = addNextField<BooleanField>("colorScale");
	pad(4);
	auto forcePointPosition = addNextField<BooleanField>("forcePointPosition");
	pad(4);
	auto forcePointScale = addNextField<BooleanField>("forcePointScale");
	
	value = {
		(coneMagnitude != nullptr) ? coneMagnitude->getValue() : false, 
		(accelerationScale != nullptr) ? accelerationScale->getValue() : false,
		(spawnAreaParams != nullptr) ? spawnAreaParams->getValue() : false,
		(emissionRate != nullptr) ? emissionRate->getValue() : false,
		(lifetime != nullptr) ? lifetime->getValue() : false,
		(initialAngularVelocity != nullptr) ? initialAngularVelocity->getValue() : false,
		(velocityFeedbackScale != nullptr) ? velocityFeedbackScale->getValue() : false,
		(maxParticles != nullptr) ? maxParticles->getValue() : false,
		(rotationDeg != nullptr) ? rotationDeg->getValue() : false,
		(baseScale != nullptr) ? baseScale->getValue() : false,
		(colorScale != nullptr) ? colorScale->getValue() : false,
		(forcePointPosition != nullptr) ? forcePointPosition->getValue() : false,
		(forcePointScale != nullptr) ? forcePointScale->getValue() : false,
	};
}

void TimelineFlagsField::printJson(std::ostream& out, std::string prefix) {
	out << "\"0x" << std::hex << getValue() << std::dec;
	
	std::vector<std::string> setFlags;
	for (long long bit = 0; bit < 32; bit++) {
		if (getValue() & (1 << bit)) {
			switch (static_cast<TimelineFlags>(1 << bit)) {
			case TimelineFlags::Loop:
				setFlags.push_back("Loop");
				break;
			case TimelineFlags::Flag0x2:
				setFlags.push_back("Flag0x2");
				break;
			case TimelineFlags::Flag0x4:
				setFlags.push_back("Flag0x4");
				break;
			case TimelineFlags::Flag0x8:
				setFlags.push_back("Flag0x8");
				break;
			case TimelineFlags::Flag0x10:
				setFlags.push_back("Flag0x10");
				break;
			case TimelineFlags::Flag0x20:
				setFlags.push_back("Flag0x20");
				break;
			case TimelineFlags::Flag0x40:
				setFlags.push_back("Flag0x40");
				break;
			case TimelineFlags::Flag0x80:
				setFlags.push_back("Flag0x80");
				break;
			case TimelineFlags::LerpConeMagnitude:
				setFlags.push_back("LerpConeMagnitude");
				break;
			case TimelineFlags::LerpAccelerationScale:
				setFlags.push_back("LerpAccelerationScale");
				break;
			case TimelineFlags::LerpSpawnAreaParams:
				setFlags.push_back("LerpSpawnAreaParams");
				break;
			case TimelineFlags::LerpEmissionRate:
				setFlags.push_back("LerpEmissionRate");
				break;
			case TimelineFlags::LerpLifetime:
				setFlags.push_back("LerpLifetime");
				break;
			case TimelineFlags::LerpInitialAngularVelocity:
				setFlags.push_back("LerpInitialAngularVelocity");
				break;
			case TimelineFlags::LerpVelocityFeedbackScale:
				setFlags.push_back("LerpVelocityFeedbackScale");
				break;
			case TimelineFlags::LerpMaxParticles:
				setFlags.push_back("LerpMaxParticles");
				break;
			case TimelineFlags::LerpRotationDeg:
				setFlags.push_back("LerpRotationDeg");
				break;
			case TimelineFlags::LerpBaseScale:
				setFlags.push_back("LerpBaseScale");
				break;
			case TimelineFlags::LerpColorScale:
				setFlags.push_back("LerpColorScale");
				break;
			case TimelineFlags::LerpForcePointPosition:
				setFlags.push_back("LerpForcePointPosition");
				break;
			case TimelineFlags::LerpForcePointScale:
				setFlags.push_back("LerpForcePointScale");
				break;
			case TimelineFlags::Flag0x200000:
				setFlags.push_back("Flag0x200000");
				break;
			case TimelineFlags::Flag0x400000:
				setFlags.push_back("Flag0x400000");
				break;
			case TimelineFlags::Flag0x800000:
				setFlags.push_back("Flag0x800000");
				break;
			case TimelineFlags::EnableBezierCurve:
				setFlags.push_back("EnableBezierCurve");
				break;
			default:
				setFlags.push_back("UnknownFlag");
				setFailed();
				break;
			}
		}
	}
	
	if (!setFlags.empty()) {
		out << " = ";
		if (setFlags.size() == 1) {
			out << setFlags.at(0);
		} else {
			for (unsigned long long index = 0; index < setFlags.size(); index++) {
				out << setFlags.at(index);
				if (index != setFlags.size() - 1) {
					out << " | ";
				}
			}
		}
	}
	
	out << "\"";
}

void EmitterParamsFlagsField::printJson(std::ostream& out, std::string prefix) {
	out << "\"0x" << std::hex << getValue() << std::dec;
	
	std::vector<std::string> setFlags;
	for (long long bit = 0; bit < 32; bit++) {
		if (getValue() & (1 << bit)) {
			switch (static_cast<EmitterParamsFlags>(1 << bit)) {
			case EmitterParamsFlags::RandomStartingResource:
				setFlags.push_back("RandomStartingResource");
				break;
			case EmitterParamsFlags::AnimateResource:
				setFlags.push_back("AnimateResource");
				break;
			case EmitterParamsFlags::AnimationRandomStart:
				setFlags.push_back("AnimationRandomStart");
				break;
			case EmitterParamsFlags::YZXBasis:
				setFlags.push_back("YZXBasis");
				break;
			case EmitterParamsFlags::XZYBasis:
				setFlags.push_back("XZYBasis");
				break;
			case EmitterParamsFlags::XYZBasis:
				setFlags.push_back("XYZBasis");
				break;
			case EmitterParamsFlags::EmitterBasis:
				setFlags.push_back("EmitterBasis");
				break;
			case EmitterParamsFlags::Flag0x80:
				setFlags.push_back("Flag0x80");
				break;
			case EmitterParamsFlags::ParticleFollowPath:
				setFlags.push_back("ParticleFollowPath");
				break;
			case EmitterParamsFlags::EmitterFollowPath:
				setFlags.push_back("EmitterFollowPath");
				break;
			case EmitterParamsFlags::OrbitPath:
				setFlags.push_back("OrbitPath");
				break;
			case EmitterParamsFlags::OrbitTangent:
				setFlags.push_back("OrbitTangent");
				break;
			case EmitterParamsFlags::OrbitX:
				setFlags.push_back("OrbitX");
				break;
			case EmitterParamsFlags::OrbitY:
				setFlags.push_back("OrbitY");
				break;
			case EmitterParamsFlags::OrbitZ:
				setFlags.push_back("OrbitZ");
				break;
			case EmitterParamsFlags::PathSpawn:
				setFlags.push_back("PathSpawn");
				break;
			case EmitterParamsFlags::Subemitter:
				setFlags.push_back("Subemitter");
				break;
			case EmitterParamsFlags::ParticleFollowEmitter:
				setFlags.push_back("ParticleFollowEmitter");
				break;
			case EmitterParamsFlags::DisableLoopResource:
				setFlags.push_back("DisableLoopResource");
				break;
			case EmitterParamsFlags::FaceOppositeEmitterBasis:
				setFlags.push_back("FaceOppositeEmitterBasis");
				break;
			case EmitterParamsFlags::LoopAge:
				setFlags.push_back("LoopAge");
				break;
			case EmitterParamsFlags::ClockwiseAngularVelocity:
				setFlags.push_back("ClockwiseAngularVelocity");
				break;
			case EmitterParamsFlags::CounterClockwiseAngularVelocity:
				setFlags.push_back("CounterClockwiseAngularVelocity");
				break;
			case EmitterParamsFlags::EmitterXVerticalBasis:
				setFlags.push_back("EmitterXVerticalBasis");
				break;
			case EmitterParamsFlags::EmitterZVerticalBasis:
				setFlags.push_back("EmitterZVerticalBasis");
				break;
			case EmitterParamsFlags::EmitterYVerticalBasis:
				setFlags.push_back("EmitterYVerticalBasis");
				break;
			case EmitterParamsFlags::VelocityVerticalBasis:
				setFlags.push_back("VelocityVerticalBasis");
				break;
			case EmitterParamsFlags::ForceParticleParallelogramDiagonals:
				setFlags.push_back("ForceParticleParallelogramDiagonals");
				break;
			case EmitterParamsFlags::ClampAge:
				setFlags.push_back("ClampAge");
				break;
			case EmitterParamsFlags::DisableAging:
				setFlags.push_back("DisableAging");
				break;
			case EmitterParamsFlags::ForceTriangleStrip:
				setFlags.push_back("ForceTriangleStrip");
				break;
			case EmitterParamsFlags::DisableEmissionReduction:
				setFlags.push_back("DisableEmissionReduction");
				break;
			default:
				setFlags.push_back("UnknownFlag");
				setFailed();
				break;
			}
		}
	}
	
	if (!setFlags.empty()) {
		out << " = ";
		if (setFlags.size() == 1) {
			out << setFlags.at(0);
		} else {
			for (unsigned long long index = 0; index < setFlags.size(); index++) {
				out << setFlags.at(index);
				if (index != setFlags.size() - 1) {
					out << " | ";
				}
			}
		}
	}
	
	out << "\"";
}

void PathFlagsField::printJson(std::ostream& out, std::string prefix) {
	out << "\"0x" << std::hex << getValue() << std::dec;
	
	std::vector<std::string> setFlags;
	for (long long bit = 0; bit < 32; bit++) {
		if (getValue() & (1 << bit)) {
			switch (static_cast<PathFlags>(1 << bit)) {
			case PathFlags::EnablePathWithOffset:
				setFlags.push_back("EnablePathWithOffset");
				break;
			case PathFlags::EnablePathWithoutOffset:
				setFlags.push_back("EnablePathWithoutOffset");
				break;
			case PathFlags::ProgressUsesPointUnits:
				setFlags.push_back("ProgressUsesPointUnits");
				break;
			default:
				setFlags.push_back("UnknownFlag");
				setFailed();
				break;
			}
		}
	}
	
	if (!setFlags.empty()) {
		out << " = ";
		if (setFlags.size() == 1) {
			out << setFlags.at(0);
		} else {
			for (unsigned long long index = 0; index < setFlags.size(); index++) {
				out << setFlags.at(index);
				if (index != setFlags.size() - 1) {
					out << " | ";
				}
			}
		}
	}
	
	out << "\"";
}

void MiscEmitterFlagsField::printJson(std::ostream& out, std::string prefix) {
	out << "\"0x" << std::hex << getValue() << std::dec;
	
	std::vector<std::string> setFlags;
	for (long long bit = 0; bit < 32; bit++) {
		if (getValue() & (1 << bit)) {
			switch (static_cast<MiscEmitterFlags>(1 << bit)) {
			case MiscEmitterFlags::StaticScale:
				setFlags.push_back("StaticScale");
				break;
			case MiscEmitterFlags::ZeroInitialAngularVelocity:
				setFlags.push_back("ZeroInitialAngularVelocity");
				break;
			case MiscEmitterFlags::EnableTriangleStripParams:
				setFlags.push_back("EnableTriangleStripParams");
				break;
			case MiscEmitterFlags::BasicAliveChecks:
				setFlags.push_back("BasicAliveChecks");
				break;
			case MiscEmitterFlags::DisableSpawnWhenStatic:
				setFlags.push_back("DisableSpawnWhenStatic");
				break;
			case MiscEmitterFlags::PerEmitterPool:
				setFlags.push_back("PerEmitterPool");
				break;
			case MiscEmitterFlags::RandomizeVariance:
				setFlags.push_back("RandomizeVariance");
				break;
			case MiscEmitterFlags::DisableLoopPath:
				setFlags.push_back("DisableLoopPath");
				break;
			case MiscEmitterFlags::Flag0x100:
				setFlags.push_back("Flag0x100");
				break;
			case MiscEmitterFlags::EnableTextureScroll:
				setFlags.push_back("EnableTextureScroll");
				break;
			default:
				setFlags.push_back("UnknownFlag");
				setFailed();
				break;
			}
		}
	}
	
	if (!setFlags.empty()) {
		out << " = ";
		if (setFlags.size() == 1) {
			out << setFlags.at(0);
		} else {
			for (unsigned long long index = 0; index < setFlags.size(); index++) {
				out << setFlags.at(index);
				if (index != setFlags.size() - 1) {
					out << " | ";
				}
			}
		}
	}
	
	out << "\"";
}

void InitialAngularVelocityFlagsField::printJson(std::ostream& out, std::string prefix) {
	out << "\"0x" << std::hex << getValue() << std::dec;
	
	std::vector<std::string> setFlags;
	for (long long bit = 0; bit < 32; bit++) {
		if (getValue() & (1 << bit)) {
			switch (static_cast<InitialAngularVelocityFlags>(1 << bit)) {
			case InitialAngularVelocityFlags::Flag0x1:
				setFlags.push_back("Flag0x1");
				break;
			case InitialAngularVelocityFlags::Flag0x2:
				setFlags.push_back("Flag0x2");
				break;
			case InitialAngularVelocityFlags::Flag0x4:
				setFlags.push_back("Flag0x4");
				break;
			case InitialAngularVelocityFlags::Flag0x8:
				setFlags.push_back("Flag0x8");
				break;
			case InitialAngularVelocityFlags::Flag0x10:
				setFlags.push_back("Flag0x10");
				break;
			case InitialAngularVelocityFlags::Flag0x20:
				setFlags.push_back("Flag0x20");
				break;
			case InitialAngularVelocityFlags::Flag0x40:
				setFlags.push_back("Flag0x40");
				break;
			case InitialAngularVelocityFlags::Flag0x80:
				setFlags.push_back("Flag0x80");
				break;
			case InitialAngularVelocityFlags::Flag0x100:
				setFlags.push_back("Flag0x100");
				break;
			case InitialAngularVelocityFlags::Flag0x200:
				setFlags.push_back("Flag0x200");
				break;
			case InitialAngularVelocityFlags::Flag0x400:
				setFlags.push_back("Flag0x400");
				break;
			case InitialAngularVelocityFlags::Flag0x800:
				setFlags.push_back("Flag0x800");
				break;
			case InitialAngularVelocityFlags::Flag0x1000:
				setFlags.push_back("Flag0x1000");
				break;
			case InitialAngularVelocityFlags::Flag0x2000:
				setFlags.push_back("Flag0x2000");
				break;
			default:
				setFlags.push_back("UnknownFlag");
				setFailed();
				break;
			}
		}
	}
	
	if (!setFlags.empty()) {
		out << " = ";
		if (setFlags.size() == 1) {
			out << setFlags.at(0);
		} else {
			for (unsigned long long index = 0; index < setFlags.size(); index++) {
				out << setFlags.at(index);
				if (index != setFlags.size() - 1) {
					out << " | ";
				}
			}
		}
	}
	
	out << "\"";
}

void EmitterFlagsField::printJson(std::ostream& out, std::string prefix) {
	out << "\"0x" << std::hex << getValue() << std::dec;
	
	std::vector<std::string> setFlags;
	for (long long bit = 0; bit < 32; bit++) {
		if (getValue() & (1 << bit)) {
			switch (static_cast<EmitterFlags>(1 << bit)) {
			case EmitterFlags::Paused:
				setFlags.push_back("Paused");
				break;
			case EmitterFlags::Active:
				setFlags.push_back("Active");
				break;
			case EmitterFlags::Flag0x4:
				setFlags.push_back("Flag0x4");
				break;
			case EmitterFlags::SpawnsDisabled:
				setFlags.push_back("SpawnsDisabled");
				break;
			case EmitterFlags::DestroyWhenEmpty:
				setFlags.push_back("DestroyWhenEmpty");
				break;
			case EmitterFlags::Subemitter:
				setFlags.push_back("Subemitter");
				break;
			case EmitterFlags::StartDelay:
				setFlags.push_back("StartDelay");
				break;
			case EmitterFlags::CustomSpawn:
				setFlags.push_back("CustomSpawn");
				break;
			case EmitterFlags::StaggerSpawn:
				setFlags.push_back("StaggerSpawn");
				break;
			case EmitterFlags::SimulateParticles:
				setFlags.push_back("SimulateParticles");
				break;
			case EmitterFlags::Flag0x400:
				setFlags.push_back("Flag0x400");
				break;
			case EmitterFlags::AliveWhenUnpaused:
				setFlags.push_back("AliveWhenUnpaused");
				break;
			case EmitterFlags::AliveWhenSpawnsEnabled:
				setFlags.push_back("AliveWhenSpawnsEnabled");
				break;
			case EmitterFlags::AliveWhenParticles:
				setFlags.push_back("AliveWhenParticles");
				break;
			case EmitterFlags::AliveWhenTimelineUnfinished:
				setFlags.push_back("AliveWhenTimelineUnfinished");
				break;
			case EmitterFlags::Flag0x8000:
				setFlags.push_back("Flag0x8000");
				break;
			case EmitterFlags::SkipNextSpawn:
				setFlags.push_back("SkipNextSpawn");
				break;
			case EmitterFlags::NextSpawnSkipped:
				setFlags.push_back("NextSpawnSkipped");
				break;
			case EmitterFlags::QueueInitialSpawn:
				setFlags.push_back("QueueInitialSpawn");
				break;
			case EmitterFlags::Flag0x80000:
				setFlags.push_back("Flag0x80000");
				break;
			case EmitterFlags::Flag0x100000:
				setFlags.push_back("Flag0x100000");
				break;
			default:
				setFlags.push_back("UnknownFlag");
				setFailed();
				break;
			}
		}
	}
	
	if (!setFlags.empty()) {
		out << " = ";
		if (setFlags.size() == 1) {
			out << setFlags.at(0);
		} else {
			for (unsigned long long index = 0; index < setFlags.size(); index++) {
				out << setFlags.at(index);
				if (index != setFlags.size() - 1) {
					out << " | ";
				}
			}
		}
	}
	
	out << "\"";
}

SpawnTypeField::SpawnTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	UnsignedCharField(interpreter, parent, absoluteOffset) 
{
	switch (UnsignedCharField::getValue()) {
	case 0:
		value = SpawnType::BoxPositionConeVelocity0x0;
		break;
	case 1:
		value = SpawnType::EllipsoidSurface;
		break;
	case 2:
		value = SpawnType::ConeSurfacePositionConeVelocity;
		break;
	case 3:
		value = SpawnType::CylinderSurface;
		break;
	case 4:
		value = SpawnType::BoxPositionConeVelocity0x4;
		break;
	case 5:
		value = SpawnType::Ellipsoid;
		break;
	case 6:
		value = SpawnType::ConePositionConeVelocity;
		break;
	case 7:
		value = SpawnType::Cylinder;
		break;
	case 8:
		value = SpawnType::OriginPositionConeVelocity;
		break;
	case 9:
		value = SpawnType::CustomSpawn;
		break;
	case 0xa:
		value = SpawnType::SphereSectorSurface;
		break;
	case 0xb:
		value = SpawnType::SphereSector;
		break;
	default:
		setFailed();
		value = SpawnType::Invalid;
		break;
	}
}

void SpawnTypeField::printJson(std::ostream& out, std::string prefix) {
	out << "\"";
	switch (value) {
	case SpawnType::BoxPositionConeVelocity0x0:
		out << "BoxPositionConeVelocity0x0";
		break;
	case SpawnType::EllipsoidSurface:
		out << "EllipsoidSurface";
		break;
	case SpawnType::ConeSurfacePositionConeVelocity:
		out << "ConeSurfacePositionConeVelocity";
		break;
	case SpawnType::CylinderSurface:
		out << "CylinderSurface";
		break;
	case SpawnType::BoxPositionConeVelocity0x4:
		out << "BoxPositionConeVelocity0x4";
		break;
	case SpawnType::Ellipsoid:
		out << "Ellipsoid";
		break;
	case SpawnType::ConePositionConeVelocity:
		out << "ConePositionConeVelocity";
		break;
	case SpawnType::Cylinder:
		out << "Cylinder";
		break;
	case SpawnType::OriginPositionConeVelocity:
		out << "OriginPositionConeVelocity";
		break;
	case SpawnType::CustomSpawn:
		out << "CustomSpawn";
		break;
	case SpawnType::SphereSectorSurface:
		out << "SphereSectorSurface";
		break;
	case SpawnType::SphereSector:
		out << "SphereSector";
		break;
	case SpawnType::Invalid:
		out << "Invalid";
		break;
	}
	out << "\"";
}

RenderTypeField::RenderTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	UnsignedCharField(interpreter, parent, absoluteOffset) 
{
	switch (UnsignedCharField::getValue()) {
	case 0:
		value = RenderType::ParticleParallelogramSpans;
		break;
	case 1:
		value = RenderType::ParticleParallelogramDiagonals;
		break;
	case 2:
		value = RenderType::TriangleStrip;
		break;
	case 3:
		value = RenderType::ParticleTriangle;
		break;
	case 4:
		value = RenderType::Triangle;
		break;
	default:
		setFailed();
		value = RenderType::Invalid;
		break;
	}
}

void RenderTypeField::printJson(std::ostream& out, std::string prefix) {
	out << "\"";
	switch (value) {
	case RenderType::ParticleParallelogramSpans:
		out << "ParticleParallelogramSpans";
		break;
	case RenderType::ParticleParallelogramDiagonals:
		out << "ParticleParallelogramDiagonals";
		break;
	case RenderType::TriangleStrip:
		out << "TriangleStrip";
		break;
	case RenderType::ParticleTriangle:
		out << "ParticleTriangle";
		break;
	case RenderType::Triangle:
		out << "Triangle";
		break;
	case RenderType::Invalid:
		out << "Invalid";
		break;
	}
	out << "\"";
}

ForceTypeField::ForceTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	FloatField(interpreter, parent, absoluteOffset) 
{
	switch (static_cast<int>(FloatField::getValue())) {
	case 0:
		value = ForceType::Push;
		break;
	case 1:
		value = ForceType::Pull;
		break;
	case 2:
		value = ForceType::RandomJitter;
		break;
	case 4:
		value = ForceType::Constant;
		break;
	default:
		setFailed();
		value = ForceType::Invalid;
		break;
	}
}

void ForceTypeField::printJson(std::ostream& out, std::string prefix) {
	out << "\"";
	switch (value) {
	case ForceType::Push:
		out << "Push";
		break;
	case ForceType::Pull:
		out << "Pull";
		break;
	case ForceType::RandomJitter:
		out << "RandomJitter";
		break;
	case ForceType::Constant:
		out << "Constant";
		break;
	case ForceType::Invalid:
		out << "Invalid";
		break;
	}
	out << "\"";
}

ResourceTypeField::ResourceTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	IntField(interpreter, parent, absoluteOffset) 
{
	switch (IntField::getValue()) {
	case 1:
		value = ResourceType::Type0x1;
		break;
	case 2:
		value = ResourceType::Type0x2;
		break;
	case 3:
		value = ResourceType::Type0x3;
		break;
	case 4:
		value = ResourceType::Type0x4;
		break;
	default:
		setFailed();
		value = ResourceType::Invalid;
		break;
	}
}

void ResourceTypeField::printJson(std::ostream& out, std::string prefix) {
	out << "\"";
	switch (value) {
	case ResourceType::Type0x1:
		out << "Type0x1";
		break;
	case ResourceType::Type0x2:
		out << "Type0x2";
		break;
	case ResourceType::Type0x3:
		out << "Type0x3";
		break;
	case ResourceType::Type0x4:
		out << "Type0x4";
		break;
	case ResourceType::Invalid:
		out << "Invalid";
		break;
	}
	out << "\"";
}

EventTypeField::EventTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	IntField(interpreter, parent, absoluteOffset) 
{
	switch (IntField::getValue()) {
	case 0x1000001:
		value = EventType::Type0x1000001;
		break;
	case 0x1000002:
		value = EventType::Type0x1000002;
		break;
	case 0x1000003:
		value = EventType::Type0x1000003;
		break;
	case 0x1000004:
		value = EventType::Type0x1000004;
		break;
	case 0x1000005:
		value = EventType::Type0x1000005;
		break;
	case 0x1000006:
		value = EventType::Type0x1000006;
		break;
	case 0x1000007:
		value = EventType::SetLoopTimeline;
		break;
	case 0x1000008:
		value = EventType::ResetTimeline;
		break;
	case 0x1000009:
		value = EventType::Type0x1000009;
		break;
	case 0x100000a:
		value = EventType::ActivateEmitter;
		break;
	case 0x100000b:
		value = EventType::DisableEmitterSpawns;
		break;
	case 0x100000c:
		value = EventType::Type0x100000c;
		break;
	case 0x100000d:
		value = EventType::RestartEmitter;
		break;
	case 0x100000e:
		value = EventType::PauseEmitter;
		break;
	case 0x100000f:
		value = EventType::DisableEmitterParticles;
		break;
	case 0x1000010:
		value = EventType::Type0x1000010;
		break;
	default:
		setFailed();
		value = EventType::Invalid;
		break;
	}
}

void EventTypeField::printJson(std::ostream& out, std::string prefix) {
	out << "\"";
	switch (value) {
	case EventType::Type0x1000001:
		out << "Type0x1000001";
		break;
	case EventType::Type0x1000002:
		out << "Type0x1000002";
		break;
	case EventType::Type0x1000003:
		out << "Type0x1000003";
		break;
	case EventType::Type0x1000004:
		out << "Type0x1000004";
		break;
	case EventType::Type0x1000005:
		out << "Type0x1000005";
		break;
	case EventType::Type0x1000006:
		out << "Type0x1000006";
		break;
	case EventType::SetLoopTimeline:
		out << "SetLoopTimeline";
		break;
	case EventType::ResetTimeline:
		out << "ResetTimeline";
		break;
	case EventType::Type0x1000009:
		out << "Type0x1000009";
		break;
	case EventType::ActivateEmitter:
		out << "ActivateEmitter";
		break;
	case EventType::DisableEmitterSpawns:
		out << "DisableEmitterSpawns";
		break;
	case EventType::Type0x100000c:
		out << "Type0x100000c (sound track?)";
		break;
	case EventType::RestartEmitter:
		out << "RestartEmitter";
		break;
	case EventType::PauseEmitter:
		out << "PauseEmitter";
		break;
	case EventType::DisableEmitterParticles:
		out << "DisableEmitterParticles";
		break;
	case EventType::Type0x1000010:
		out << "Type0x1000010 (effect?)";
		break;
	case EventType::Invalid:
		out << "Invalid";
		break;
	}
	out << "\"";
}



