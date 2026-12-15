#include "BasicForkTypes.h"

#include "PsbInterpreter.h"

PsbInterpreter::PsbInterpreter(std::string filePath) : BinaryFileInterpreter(filePath) {
	fileStructure.addNextField<FileHeader>("fileHeader");
}

PsbInterpreter::FileHeader::FileHeader(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(0x40);
	
	auto magicBytes = addNextField<StringField>("magicBytes", 4, false);
	if (magicBytes != nullptr && !(magicBytes->getValue().substr(0, 3) == "PSB" && magicBytes->getValue().at(3) == 0)) {
		setFailed();
		return;
	}
	
	curSize += 3;
	
	auto version = addNextField<UnsignedCharField>("version");
	PsbInterpreter* psbInterpreter = dynamic_cast<PsbInterpreter*>(interpreter);
	if (version == nullptr) {
		return;
	} else {
		switch (version->getValue()) {
		case 0x46:
			psbInterpreter->useLongLongPointers = false;
			psbInterpreter->extendedEmitterParams = false;
			break;
		case 0x76:
			psbInterpreter->useLongLongPointers = true;
			psbInterpreter->extendedEmitterParams = true;
			break;
		case 0x86:
			psbInterpreter->useLongLongPointers = true;
			psbInterpreter->extendedEmitterParams = false;
			break;
		default:
			setFailed();
			return;
		}
	}
	
	auto fileSize = addNextField<IntField>("fileSize (minus 0x40)");
	if (fileSize != nullptr && fileSize->getValue() + 0x40 != interpreter->getFileSize()) {
		setFailed();
	}
	
	auto headOffset = addNextField<IntPointerField>("headOffset", absoluteOffset);
	if (headOffset != nullptr) {
		psbInterpreter->addPsbNode(headOffset->getValue());
	}
}

PsbInterpreter::PsbNode::PsbNode(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(0x110);
	addField<StringField>("name", 0, 0x100);
	
	auto nextNodePointer = addNextField<IntPointerField>("nextNodePointer", absoluteOffset);
	auto childPointer = addNextField<IntPointerField>("childPointer", absoluteOffset);
	auto childType = addNextField<ChildTypeField>("childType");
	auto last = addNextField<BooleanField>("last");
	
	if (nextNodePointer != nullptr) {
		if (last != nullptr && !last->getValue()) {
			dynamic_cast<PsbInterpreter*>(interpreter)->addPsbNode(nextNodePointer->getValue());
		} else {
			nextNodePointer->invalidate();
		}
	}
	
	if (childPointer != nullptr) {
		if (childType != nullptr) {
			switch (childType->getValue()) {
			case EmitterParams:
				enableAutomaticOwnership();
				addField<PsbInterpreter::EmitterParams>("emitterParams", childPointer->getValue() - absoluteOffset);
				disableAutomaticOwnership();
				break;
			case Timeline:
				enableAutomaticOwnership();
				addField<PsbInterpreter::Timeline>("timeline", childPointer->getValue() - absoluteOffset, -1);
				disableAutomaticOwnership();
				break;
			case SubeffectPlacement:
				takeOwnership(0x44, childPointer->getValue() - absoluteOffset);
				addField<PsbInterpreter::SubeffectPlacement>("subeffectPlacement", childPointer->getValue() - absoluteOffset);
				break;
			case EmitterVarianceParams:
				enableAutomaticOwnership();
				addField<PsbInterpreter::EmitterVarianceParams>("emitterVarianceParams", childPointer->getValue() - absoluteOffset);
				disableAutomaticOwnership();
				break;
			case PsbExtraNode:
				dynamic_cast<PsbInterpreter*>(interpreter)->addPsbExtraNode(childPointer->getValue());
				break;
			case Invalid:
				childPointer->invalidate();
				break;
			}
		} else {
			childPointer->invalidate();
		}
	}
}

PsbInterpreter::PsbNode::ChildTypeField::ChildTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	GenericField(interpreter, parent, absoluteOffset) 
{
	takeOwnership(1);
	switch (readValue(0)) {
	case 0:
		value = EmitterParams;
		break;
	case 1:
		value = Timeline;
		break;
	case 2:
		value = SubeffectPlacement;
		break;
	case 3:
		value = EmitterVarianceParams;
		break;
	case 4:
		value = PsbExtraNode;
		break;
	default:
		setFailed();
		value = Invalid;
		break;
	}
}

void PsbInterpreter::PsbNode::ChildTypeField::printJson(std::ostream& out, std::string prefix) {
	out << "\"";
	switch (value) {
	case EmitterParams:
		out << "EmitterParams";
		break;
	case Timeline:
		out << "Timeline";
		break;
	case SubeffectPlacement:
		out << "SubeffectPlacement";
		break;
	case EmitterVarianceParams:
		out << "EmitterVarianceParams";
		break;
	case PsbExtraNode:
		out << "PsbExtraNode";
		break;
	case Invalid:
		out << "Invalid";
		break;
	}
	out << "\"";
}

PsbInterpreter::EmitterParams::EmitterParams(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, GenericStructure* keyframe) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	long long pointerOffset = (keyframe != nullptr) ? keyframe->getAbsoluteOffset() : absoluteOffset;
	
	takeOwnership(0x10);
	addNextField<IntField>("header size? (always 0x50)");
	auto paramsSize = addNextField<IntField>("paramsSize");
	addNextField<IntField>("id?");
	auto version = addNextField<IntField>("version");
	
	if (version == nullptr || paramsSize == nullptr) {
		return;
	}
	
	PsbInterpreter* psbInterpreter = dynamic_cast<PsbInterpreter*>(interpreter);
	switch (version->getValue()) {
	case 0x74:
		if (!psbInterpreter->useLongLongPointers) {
			if (!psbInterpreter->extendedEmitterParams && paramsSize->getValue() == 0x200) {
				takeOwnership(paramsSize->getValue() - curSize);
			} else {
				setFailed();
				return;
			}
		} else {
			if (!psbInterpreter->extendedEmitterParams && keyframe == nullptr && paramsSize->getValue() == 0x240) {
				takeOwnership(paramsSize->getValue() - curSize);
			} else if (!psbInterpreter->extendedEmitterParams && keyframe != nullptr && paramsSize->getValue() == 0x23c) {
				takeOwnership(paramsSize->getValue() - 4 - curSize);
			} else {
				setFailed();
				return;
			}
		}
		break;
	case 0x76:
		if (psbInterpreter->extendedEmitterParams && psbInterpreter->useLongLongPointers && paramsSize->getValue() == 0x2b8) {
			takeOwnership(paramsSize->getValue() - curSize);
		} else {
			setFailed();
			return;
		}
		break;
	default:
		setFailed();
		return;
	}
	
	addNextField<ColorField>("colorPhase1");
	addNextField<ColorField>("colorPhase2");
	addNextField<ColorField>("colorPhase3");
	addNextField<ColorField>("colorPhase4");
	addNextField<FloatField>("colorPhase2Point");
	addNextField<FloatField>("colorPhase3Point");
	addNextField<FloatField>("minLifetime");
	addNextField<FloatField>("maxLifetime");
	addNextField<FloatField>("minInitalVelocity");
	addNextField<FloatField>("maxInitalVelocity");
	addNextField<EmitterParamsFlagsField>("emitterParamsFlags");
	addNextField<FloatField>("maxScalePhase1");
	addNextField<FloatField>("maxScalePhase2");
	addNextField<FloatField>("maxScalePhase3");
	addNextField<FloatField>("scalePhase2Point");
	addNextField<FloatField>(psbInterpreter->extendedEmitterParams ? "old minInitialAngularVelocity" : "minInitialAngularVelocity");
	addNextField<FloatField>(psbInterpreter->extendedEmitterParams ? "old maxInitialAngularVelocity" : "maxInitialAngularVelocity");
	addNextField<FloatField>("velocityFeedbackScale");
	addNextField<Point3FField>("baseScale");
	addNextField<FloatField>("unknown float 1 (always 1)");
	addNextField<Point3FField>(psbInterpreter->extendedEmitterParams ? "minRotationDeg" : "rotationDeg");
	addNextField<FloatField>("minInitialRotation");
	addNextField<FloatField>("redScale");
	addNextField<FloatField>("greenScale");
	addNextField<FloatField>("blueScale");
	addNextField<FloatField>("alphaScale");
	addNextField<FloatField>("minScalePhase1");
	addNextField<FloatField>("minScalePhase2");
	addNextField<FloatField>("minScalePhase3");
	addNextField<FloatField>("prewarmTime");
	addNextField<FloatField>("unknown float 2 (ranges from 0.1 to 100)");
	addNextField<FloatField>("emissionRate");
	addNextField<FloatField>("accelerationScale");
	addNextField<FloatField>("spawnAreaParam1");
	addNextField<FloatField>("spawnAreaParam2");
	addNextField<FloatField>("spawnAreaParam3");
	addNextField<FloatField>("coneMagnitude");
	addNextField<FloatField>("maxParticles");
	addNextField<SpawnTypeField>("spawnType");
	addNextField<RenderTypeField>("renderType");
	pad(4);
	addNextField<Point3FField>("unknown Point3F 1 (min?)");
	addNextField<Point3FField>("unknown Point3F 2 (max?)");
	addNextField<IntField>("burstCount");
	addNextField<FloatField>("resourceRate");
	addNextField<IntField>("unknown int 1 (flags?)");
	addNextField<FloatField>("timeScale");
	auto numForcePoints = addNextField<IntField>("numForcePoints");
	std::shared_ptr<AbstractPointerField> forcePointsPointer = psbInterpreter->addPointerField(this, "forcePointsPointer", pointerOffset);
	auto customDataSize = addNextField<IntField>("customDataSize");
	std::shared_ptr<AbstractPointerField> customDataPointer = psbInterpreter->addPointerField(this, "customDataPointer", pointerOffset);
	auto numResources = addNextField<IntField>("numResources");
	
	std::shared_ptr<AbstractPointerField> currentResource = psbInterpreter->addPointerField(this, "currentResource (set in code)", pointerOffset);
	if (currentResource != nullptr) {
		currentResource->invalidate();
	}
	
	std::shared_ptr<AbstractPointerField> resourcesPointer = psbInterpreter->addPointerField(this, "resourcesPointer", pointerOffset);
	auto numSecondaryResources = addNextField<IntField>("numSecondaryResources?");
	std::shared_ptr<AbstractPointerField> secondaryResourcesPointer = psbInterpreter->addPointerField(this, "secondaryResourcesPointer?", pointerOffset);
	auto timelineSize = addNextField<IntField>("timelineSize");
	std::shared_ptr<AbstractPointerField> timelinePointer = psbInterpreter->addPointerField(this, "timelinePointer", pointerOffset);
	addNextField<FloatField>("unknown float 3");
	addNextField<FloatField>("unknown float 4");
	addNextField<FloatField>("unknown float 5");
	addNextField<FloatField>("unknown float 6");
	curSize++;
	addNextField<StringField>("unknown string 1", 0x20 - 1);
	auto pathFlags = addNextField<PathFlagsField>("pathFlags");
	
	addNextField<IntField>("unknown int 2 (if non zero, following pointer is rebased)");
	std::shared_ptr<AbstractPointerField> unknownPointer = psbInterpreter->addPointerField(this, "unknown pointer 1 (sometimes invalid even when rebased in code)", pointerOffset);
	if (unknownPointer != nullptr) {
		unknownPointer->invalidate();
	}
	
	std::shared_ptr<AbstractPointerField> pathPointer = psbInterpreter->addPointerField(this, "pathPointer", pointerOffset);
	auto numTertiaryResources = addNextField<IntField>("numTertiaryResources?");
	std::shared_ptr<AbstractPointerField> tertiaryResourcesPointer = psbInterpreter->addPointerField(this, "tertiaryResourcesPointer?", pointerOffset);
	addNextField<FloatField>("minPathOffset");
	addNextField<FloatField>("maxPathOffset");
	addNextField<FloatField>("pathProgressRate");
	auto numSubemitters = addNextField<IntField>("numSubemitters");
	std::shared_ptr<AbstractPointerField> subemittersPointer = psbInterpreter->addPointerField(this, "subemittersPointer", pointerOffset);
	addNextField<FloatField>("minStartDelay");
	addNextField<FloatField>("maxStartDelay");
	addNextField<IntField>("unknown int 3 (index?)");
	addNextField<TransformField>("transform");
	addNextField<FloatField>("minBurstCooldown");
	addNextField<FloatField>("maxBurstCooldown");
	addNextField<FloatField>("minJitter");
	addNextField<FloatField>("maxJitter");
	addNextField<MiscEmitterFlagsField>("miscEmitterFlags");
	std::shared_ptr<AbstractPointerField> triangleStripParamsPointer = (keyframe == nullptr || psbInterpreter->extendedEmitterParams) ? psbInterpreter->addPointerField(this, "triangleStripParamsPointer", pointerOffset) : nullptr;
	
	if (psbInterpreter->extendedEmitterParams) {
		addNextField<InitialAngularVelocityFlagsField>("initialAngularVelocityFlags");
		addNextField<Point3FField>("maxRotationDeg");
		addNextField<Point3FField>("minInitialAngularVelocity");
		addNextField<Point3FField>("maxInitialAngularVelocity");
		addNextField<FloatField>("unknown float 7");
		addNextField<FloatField>("unknown float 8");
		addNextField<FloatField>("unknown float 9");
	}
	
	if (customDataPointer != nullptr) {
		if (customDataSize != nullptr && customDataSize->getValue() > 0) {
			if (keyframe != nullptr) {
				keyframe->takeOwnership(customDataSize->getValue(), customDataPointer->getValue() - pointerOffset);
				keyframe->addDisconnectedField<CustomData>("customData", customDataPointer->getValue() - pointerOffset, customDataSize->getValue());
			} else {
				takeOwnership(customDataSize->getValue(), customDataPointer->getValue() - pointerOffset);
				addField<CustomData>("customData", customDataPointer->getValue() - pointerOffset, customDataSize->getValue());
			}
		} else {
			customDataPointer->invalidate();
		}
	}
	
	if (pathPointer != nullptr) {
		if (pathFlags != nullptr && pathFlags->getValue() != 0) {
			if (keyframe != nullptr) {
				pathPointer->invalidate();
			} else {
				enableAutomaticOwnership();
				addField<Path>("path", pathPointer->getValue() - pointerOffset, pointerOffset);
				disableAutomaticOwnership();
			}
		} else {
			pathPointer->invalidate();
		}
	}
	
	if (timelinePointer != nullptr) {
		if (timelineSize != nullptr && timelineSize->getValue() > 0) {
			if (keyframe != nullptr) {
				keyframe->takeOwnership(timelineSize->getValue(), timelinePointer->getValue() - pointerOffset);
				keyframe->addDisconnectedField<Timeline>("timeline", timelinePointer->getValue() - pointerOffset, timelineSize->getValue());
			} else {
				takeOwnership(timelineSize->getValue(), timelinePointer->getValue() - pointerOffset);
				addField<Timeline>("timeline", timelinePointer->getValue() - pointerOffset, timelineSize->getValue());
			}
		} else {
			timelinePointer->invalidate();
		}
	}
	
	if (resourcesPointer != nullptr) {
		if (numResources != nullptr && numResources->getValue() > 0) {
			long long arraySize = numResources->getValue() * (psbInterpreter->useLongLongPointers ? 0x128 : 0x120);
			if (keyframe != nullptr) {
				keyframe->takeOwnership(arraySize, resourcesPointer->getValue() - pointerOffset);
				keyframe->addDisconnectedField<ArrayField<ResourceRef>>("resources", resourcesPointer->getValue() - pointerOffset, numResources->getValue(), arraySize);
			} else {
				takeOwnership(arraySize, resourcesPointer->getValue() - pointerOffset);
				addField<ArrayField<ResourceRef>>("resources", resourcesPointer->getValue() - pointerOffset, numResources->getValue(), arraySize);
			}
		} else {
			resourcesPointer->invalidate();
		}
	}
	
	if (forcePointsPointer != nullptr) {
		if (numForcePoints != nullptr && numForcePoints->getValue() > 0) {
			if (keyframe != nullptr) {
				keyframe->takeOwnership(numForcePoints->getValue() * 0x20, forcePointsPointer->getValue() - pointerOffset);
				keyframe->addDisconnectedField<ArrayField<ForcePoint>>("forcePoints", forcePointsPointer->getValue() - pointerOffset, numForcePoints->getValue(), numForcePoints->getValue() * 0x20);
			} else {
				takeOwnership(numForcePoints->getValue() * 0x20, forcePointsPointer->getValue() - pointerOffset);
				addField<ArrayField<ForcePoint>>("forcePoints", forcePointsPointer->getValue() - pointerOffset, numForcePoints->getValue(), numForcePoints->getValue() * 0x20);
			}
		} else {
			forcePointsPointer->invalidate();
		}
	}
	
	if (secondaryResourcesPointer != nullptr) {
		if (numSecondaryResources != nullptr && numSecondaryResources->getValue() > 0) {
			long long arraySize = numSecondaryResources->getValue() * (psbInterpreter->useLongLongPointers ? 0x128 : 0x120);
			if (keyframe != nullptr) {
				keyframe->takeOwnership(arraySize, secondaryResourcesPointer->getValue() - pointerOffset);
				keyframe->addDisconnectedField<ArrayField<ResourceRef>>("secondaryResources?", secondaryResourcesPointer->getValue() - pointerOffset, numSecondaryResources->getValue(), arraySize);
			} else {
				takeOwnership(arraySize, secondaryResourcesPointer->getValue() - pointerOffset);
				addField<ArrayField<ResourceRef>>("secondaryResources?", secondaryResourcesPointer->getValue() - pointerOffset, numSecondaryResources->getValue(), arraySize);
			}
		} else {
			secondaryResourcesPointer->invalidate();
		}
	}
	
	if (tertiaryResourcesPointer != nullptr) {
		if (numTertiaryResources != nullptr && numTertiaryResources->getValue() > 0) {
			long long arraySize = numTertiaryResources->getValue() * (psbInterpreter->useLongLongPointers ? 0x128 : 0x120);
			if (keyframe != nullptr) {
				keyframe->takeOwnership(arraySize, tertiaryResourcesPointer->getValue() - pointerOffset);
				keyframe->addDisconnectedField<ArrayField<ResourceRef>>("tertiaryResources?", tertiaryResourcesPointer->getValue() - pointerOffset, numTertiaryResources->getValue(), arraySize);
			} else {
				takeOwnership(arraySize, tertiaryResourcesPointer->getValue() - pointerOffset);
				addField<ArrayField<ResourceRef>>("tertiaryResources?", tertiaryResourcesPointer->getValue() - pointerOffset, numTertiaryResources->getValue(), arraySize);
			}
		} else {
			tertiaryResourcesPointer->invalidate();
		}
	}
	
	if (subemittersPointer != nullptr) {
		if (numSubemitters != nullptr && numSubemitters->getValue() > 0) {
			long long arraySize = numSubemitters->getValue() * (psbInterpreter->useLongLongPointers ? 0x128 : 0x120);
			if (keyframe != nullptr) {
				keyframe->takeOwnership(arraySize, subemittersPointer->getValue() - pointerOffset);
				keyframe->addDisconnectedField<ArrayField<ResourceRef>>("subemitters", subemittersPointer->getValue() - pointerOffset, numSubemitters->getValue(), arraySize, true);
			} else {
				takeOwnership(arraySize, subemittersPointer->getValue() - pointerOffset);
				addField<ArrayField<ResourceRef>>("subemitters", subemittersPointer->getValue() - pointerOffset, numSubemitters->getValue(), arraySize, true);
			}
		} else {
			subemittersPointer->invalidate();
		}
	}
	
	if (triangleStripParamsPointer != nullptr && triangleStripParamsPointer->getValue() != 0) {
		if (keyframe != nullptr) {
			triangleStripParamsPointer->invalidate();
		} else {
			enableAutomaticOwnership();
			addField<TriangleStripParams>("triangleStripParams", triangleStripParamsPointer->getValue() - pointerOffset);
			disableAutomaticOwnership();
		}
	}
}

PsbInterpreter::ForcePoint::ForcePoint(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(0x20);
	addNextField<Point3FField>("position");
	addNextField<FloatField>("magnitude");
	addNextField<FloatField>("radius");
	addNextField<ForceTypeField>("type");
}

PsbInterpreter::CustomData::CustomData(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, long long size) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(size);
	for (long long numNodes = 1; curSize < size; numNodes++) {
		auto node = addNextField<Node>("node" + std::to_string(numNodes));
		if (node == nullptr) {
			break;
		}
	}
}

PsbInterpreter::CustomData::Node::Node(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(0x2c);
	addNextField<StringField>("unknown type 1", 0x20, false);
	auto payloadType = addNextField<PayloadTypeField>("payloadType");
	auto payloadSize = addNextField<IntField>("payloadSize");
	auto unknownInt = addNextField<IntField>("unknown int 1 (each payload type has unique value here?)");
	
	if (payloadSize == nullptr) {
		return;
	}
	
	takeOwnership(payloadSize->getValue());
	if (payloadType != nullptr && unknownInt != nullptr) {
		switch (payloadType->getValue()) {
			case Header:
				if (payloadSize->getValue() == 0x170 && unknownInt->getValue() == 0x34) {
					addNextField<StructHeader>("payload");
				} else {
					setFailed();
				}
				break;
			case Type0xa:
				if (payloadSize->getValue() == 0x110 && unknownInt->getValue() == 1) {
					addNextField<PayloadType0xa>("payload");
				} else {
					setFailed();
				}
				break;
			case Invalid:
				break;
		}
	}
}

PsbInterpreter::CustomData::PayloadTypeField::PayloadTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	IntField(interpreter, parent, absoluteOffset) 
{
	switch (IntField::getValue()) {
	case 3:
		value = Header;
		break;
	case 0xa:
		value = Type0xa;
		break;
	default:
		setFailed();
		value = Invalid;
		break;
	}
}

void PsbInterpreter::CustomData::PayloadTypeField::printJson(std::ostream& out, std::string prefix) {
	out << "\"";
	switch (value) {
	case Header:
		out << "Header (not always at top)";
		break;
	case Type0xa:
		out << "Type0xa";
		break;
	case Invalid:
		out << "Invalid";
		break;
	}
	out << "\"";
}

PsbInterpreter::CustomData::StructHeader::StructHeader(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(0x170);
	
	addNextField<IntField>("unknown int 1");
	addNextField<IntField>("unknown int 2");
	
	auto customDataString = addNextField<StringField>("customDataString", 0xc);
	if (customDataString != nullptr && customDataString->getValue() != "Custom Data") {
		setFailed();
	}
	
	addNextField<StringField>("unknown type 1", 0x11c, false);
	addNextField<TransformField>("transform");
}

PsbInterpreter::CustomData::PayloadType0xa::PayloadType0xa(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(0x110);
	addNextField<IntField>("unknown int 1");
	addNextField<StringField>("path", 0x100);
	addNextField<StringField>("unknown type 1", 0xc, false);
}

PsbInterpreter::ResourceRef::ResourceRef(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, bool subemitter) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	PsbInterpreter* psbInterpreter = dynamic_cast<PsbInterpreter*>(interpreter);
	takeOwnership(psbInterpreter->useLongLongPointers ? 0x128 : 0x120);
	
	if (subemitter) {
		addNextField<StringField>("unknown type 1 (just here to fit with regular ResourceRef?)", 4, false);
	} else {
		addNextField<ResourceTypeField>("type");
	}
	
	addNextField<StringField>("path", 0x100);
	pad(0x8);
	
	if (subemitter) {
		addNextField<StringField>("unknown type 2 (just here to fit with regular ResourceRef?)", 0x10, false);
	} else {
		addNextField<RectField>("rect");
	}
	
	std::shared_ptr<AbstractPointerField> resource = psbInterpreter->addPointerField(this, "resource (set in code)");
	if (resource != nullptr) {
		resource->invalidate();
	}
	
	std::shared_ptr<AbstractPointerField> unknownPointer = psbInterpreter->addPointerField(this, "unknown pointer 1");
	if (unknownPointer != nullptr) {
		unknownPointer->invalidate();
	}
}

PsbInterpreter::Path::Path(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, long long pointerOffset) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	PsbInterpreter* psbInterpreter = dynamic_cast<PsbInterpreter*>(interpreter);
	takeOwnership(psbInterpreter->useLongLongPointers ? 0x28 : 0x1c);
	
	auto numPoints = addNextField<IntField>("numPoints");
	addNextField<FloatField>("totalLength");
	std::shared_ptr<AbstractPointerField> pointsPointer = psbInterpreter->addPointerField(this, "pointsPointer", pointerOffset);
	std::shared_ptr<AbstractPointerField> deltasPointer = psbInterpreter->addPointerField(this, "deltasPointer", pointerOffset);
	addNextField<Point3FField>("basePosition");
	
	if (numPoints != nullptr && numPoints->getValue() > 0) {
		if (pointsPointer != nullptr) {
			takeOwnership(numPoints->getValue() * 0xc, pointsPointer->getValue() - absoluteOffset);
			addField<ArrayField<Point3FField>>("points", pointsPointer->getValue() - absoluteOffset, numPoints->getValue(), numPoints->getValue() * 0xc);
		}
		if (deltasPointer != nullptr) {
			takeOwnership(numPoints->getValue() * 0xc, deltasPointer->getValue() - absoluteOffset);
			addField<ArrayField<Point3FField>>("deltas", deltasPointer->getValue() - absoluteOffset, numPoints->getValue(), numPoints->getValue() * 0xc);
		}
	} else {
		if (pointsPointer != nullptr) {
			pointsPointer->invalidate();
		}
		
		if (deltasPointer != nullptr) {
			deltasPointer->invalidate();
		}
	}
}

PsbInterpreter::TriangleStripParams::TriangleStripParams(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	PsbInterpreter* psbInterpreter = dynamic_cast<PsbInterpreter*>(interpreter);
	takeOwnership(psbInterpreter->useLongLongPointers ? 0x18 : 0xc);
	
	auto numResources = addNextField<IntField>("numResources");
	
	std::shared_ptr<AbstractPointerField> unknownPointer1 = psbInterpreter->addPointerField(this, "unknown pointer 1 (set in code)");
	if (unknownPointer1 != nullptr) {
		unknownPointer1->invalidate();
	}
	
	std::shared_ptr<AbstractPointerField> resourceWeightsPointer = psbInterpreter->addPointerField(this, "resourceWeightsPointer (set in code)");
	if (resourceWeightsPointer != nullptr) {
		resourceWeightsPointer->invalidate();
	}
	
	if (psbInterpreter->extendedEmitterParams) {
		takeOwnership(8);
		addNextField<FloatField>("unknown float 1");
		pad(8);
	}
	
	if (numResources != nullptr && numResources->getValue() != 0) {
		takeOwnership(numResources->getValue() * 4 * 2);
		addNextField<ArrayField<IntField>>("unknown int array 1 (first element is the maximum number of resources to render?)", numResources->getValue(), numResources->getValue() * 4);
		addNextField<ArrayField<FloatField>>("resourceWeights", numResources->getValue(), numResources->getValue() * 4);
	}
}

PsbInterpreter::Timeline::Timeline(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, long long size) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	PsbInterpreter* psbInterpreter = dynamic_cast<PsbInterpreter*>(interpreter);
	takeOwnership(size != -1 ? size : (psbInterpreter->useLongLongPointers ? 0x58 : 0x40));
	
	addNextField<StringField>("name", 0x20);
	auto timelineFlags = addNextField<TimelineFlagsField>("flags");
	addNextField<FloatField>("timeReciprocal");
	auto numKeyframes = addNextField<IntField>("numKeyframes");
	std::shared_ptr<AbstractPointerField> keyframesPointer = psbInterpreter->addPointerField(this, "keyframesPointer");
	auto bezierOptionsSize = addNextField<IntField>("bezierOptionsSize");
	std::shared_ptr<AbstractPointerField> bezierOptionsPointer = psbInterpreter->addPointerField(this, "bezierOptionsPointer");
	auto numEvents = addNextField<IntField>("numEvents");
	std::shared_ptr<AbstractPointerField> eventsPointer = psbInterpreter->addPointerField(this, "eventsPointer");
	
	std::shared_ptr<BezierOptionsField> bezierOptions = nullptr;
	if (bezierOptionsPointer != nullptr) {
		if (bezierOptionsSize != nullptr && bezierOptionsSize->getValue() > 0) {
			if (size == -1) {
				takeOwnership(bezierOptionsSize->getValue(), bezierOptionsPointer->getValue() - absoluteOffset);
			}
			
			if (bezierOptionsSize->getValue() == 0x34) {
				bezierOptions = addField<BezierOptionsField>("bezierOptions", bezierOptionsPointer->getValue() - absoluteOffset);
			} else {
				setFailed();
				curSize += bezierOptionsSize->getValue();
			}
		} else {
			bezierOptionsPointer->invalidate();
		}
	}
	
	if (keyframesPointer != nullptr) {
		if (numKeyframes != nullptr && numKeyframes->getValue() > 0) {
			if (size == -1) {
				takeOwnership(numKeyframes->getValue() * (psbInterpreter->useLongLongPointers ? 8 : 4), keyframesPointer->getValue() - absoluteOffset);
			}
			
			bool hasSplinePoints = false;
			if (timelineFlags != nullptr && (timelineFlags->getValue() & static_cast<unsigned int>(TimelineFlags::EnableBezierCurve))) {
				hasSplinePoints = true;
			}
			
			auto addKeyframes = [&]<class ArrayType>(std::shared_ptr<ArrayType> keyframes) {
				if (keyframes != nullptr) {
					for (long long index = 0; index < numKeyframes->getValue(); index++) {
						if (keyframes->getElement(index) == nullptr) {
							break;
						}
						
						long long offset = keyframes->getElement(index)->getValue() - absoluteOffset;
						if (size == -1) {
							takeOwnership(4, offset);
							addField<IntField>("keyframeTime" + std::to_string(index + 1), offset);
						} else if (bezierOptions != nullptr) {
							enableAutomaticOwnership();
							addField<Keyframe>("keyframe" + std::to_string(index + 1), offset, bezierOptions->getValue(), hasSplinePoints);
							disableAutomaticOwnership();
						} else {
							setFailed();
						}
					}
				}
			};
			
			if (psbInterpreter->useLongLongPointers) {
				addKeyframes(
					addField<ArrayField<LongLongPointerField>>(
						"keyframes", 
						keyframesPointer->getValue() - absoluteOffset, 
						numKeyframes->getValue(), 
						numKeyframes->getValue() * 8, 
						absoluteOffset
					)
				);
			} else {
				addKeyframes(
					addField<ArrayField<IntPointerField>>(
						"keyframes", 
						keyframesPointer->getValue() - absoluteOffset, 
						numKeyframes->getValue(), 
						numKeyframes->getValue() * 4, 
						absoluteOffset
					)
				);
			}
		} else {
			keyframesPointer->invalidate();
		}
	}
	
	if (eventsPointer != nullptr) {
		if (numEvents != nullptr && numEvents->getValue() > 0) {
			if (size == -1) {
				takeOwnership(numEvents->getValue() * (psbInterpreter->useLongLongPointers ? 8 : 4), eventsPointer->getValue() - absoluteOffset);
			}
			
			auto addEvents = [&]<class ArrayType>(std::shared_ptr<ArrayType> events) {
				if (events != nullptr) {
					for (long long index = 0; index < numEvents->getValue(); index++) {
						if (events->getElement(index) == nullptr) {
							break;
						}
						
						long long offset = events->getElement(index)->getValue() - absoluteOffset;
						if (size == -1) {
							takeOwnership(0x148, offset);
						}
						addField<Event>("event" + std::to_string(index + 1), offset);
					}
				}
			};
			
			if (psbInterpreter->useLongLongPointers) {
				addEvents(
					addField<ArrayField<LongLongPointerField>>(
						"events", 
						eventsPointer->getValue() - absoluteOffset, 
						numEvents->getValue(), 
						numEvents->getValue() * 8, 
						absoluteOffset
					)
				);
			} else {
				addEvents(
					addField<ArrayField<IntPointerField>>(
						"events", 
						eventsPointer->getValue() - absoluteOffset, 
						numEvents->getValue(), 
						numEvents->getValue() * 4, 
						absoluteOffset
					)
				);
			}
		} else {
			eventsPointer->invalidate();
		}
	}
}

PsbInterpreter::Keyframe::Keyframe(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, BezierOptions bezierOptions, bool hasSplinePoints) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	PsbInterpreter* psbInterpreter = dynamic_cast<PsbInterpreter*>(interpreter);
	
	takeOwnership(4);
	addNextField<IntField>("time");
	pad(psbInterpreter->useLongLongPointers ? 8 : 4);
	
	enableAutomaticOwnership();
	auto emitterParams = addNextField<EmitterParams>("emitterParams", this);
	disableAutomaticOwnership();
	
	takeOwnership(4);
	auto splinePointsSize = addNextField<IntField>("splinePointsSize");
	pad(psbInterpreter->useLongLongPointers ? 8 : 4);
	takeOwnership(psbInterpreter->useLongLongPointers ? 8 : 4);
	auto splinePointsPointer = psbInterpreter->addPointerField(this, "splinePointsPointer");
	if (splinePointsPointer != nullptr) {
		if (hasSplinePoints && splinePointsSize != nullptr && splinePointsSize->getValue() > 0) {
			long long numForcePoints = 0;
			if (emitterParams != nullptr && emitterParams->getField<IntField>("numForcePoints") != nullptr) {
				numForcePoints = emitterParams->getField<IntField>("numForcePoints")->getValue();
			}
			
			takeOwnership(splinePointsSize->getValue(), splinePointsPointer->getValue() - absoluteOffset);
			addField<SplinePoints>("splinePoints", splinePointsPointer->getValue() - absoluteOffset, splinePointsSize->getValue(), bezierOptions, numForcePoints);
		} else {
			splinePointsPointer->invalidate();
		}
	}
}

PsbInterpreter::SplinePoints::SplinePoints(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset, long long size, BezierOptions bezierOptions, long long numForcePoints) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	bool extendedEmitterParams = dynamic_cast<PsbInterpreter*>(interpreter)->extendedEmitterParams;
	takeOwnership(size);
	
	if (bezierOptions.coneMagnitude) {
		addNextField<FloatField>("coneMagnitudeP2");
		addNextField<FloatField>("coneMagnitudeP1");
	}
	
	if (bezierOptions.accelerationScale) {
		addNextField<FloatField>("accelerationScaleP2");
		addNextField<FloatField>("accelerationScaleP1");
	}
	
	if (bezierOptions.spawnAreaParams) {
		addNextField<FloatField>("spawnAreaParam3P2");
		addNextField<FloatField>("spawnAreaParam3P1");
		addNextField<FloatField>("spawnAreaParam2P2");
		addNextField<FloatField>("spawnAreaParam2P1");
		addNextField<FloatField>("spawnAreaParam1P2");
		addNextField<FloatField>("spawnAreaParam1P1");
	}
	
	if (bezierOptions.emissionRate) {
		addNextField<FloatField>("emissionRateP2");
		addNextField<FloatField>("emissionRateP1");
	}
	
	if (bezierOptions.lifetime) {
		addNextField<FloatField>("minLifetimeP2");
		addNextField<FloatField>("minLifetimeP1");
		addNextField<FloatField>("maxLifetimeP2");
		addNextField<FloatField>("maxLifetimeP1");
	}
	
	if (bezierOptions.initialAngularVelocity) {
		if (extendedEmitterParams) {
			addNextField<FloatField>("minInitialAngularVelocityXP2");
			addNextField<FloatField>("minInitialAngularVelocityXP1");
			addNextField<FloatField>("maxInitialAngularVelocityXP2");
			addNextField<FloatField>("maxInitialAngularVelocityXP1");
			addNextField<FloatField>("minInitialAngularVelocityYP2");
			addNextField<FloatField>("minInitialAngularVelocityYP1");
			addNextField<FloatField>("maxInitialAngularVelocityYP2");
			addNextField<FloatField>("maxInitialAngularVelocityYP1");
			addNextField<FloatField>("minInitialAngularVelocityZP2");
			addNextField<FloatField>("minInitialAngularVelocityZP1");
			addNextField<FloatField>("maxInitialAngularVelocityZP2");
			addNextField<FloatField>("maxInitialAngularVelocityZP1");
		} else {
			addNextField<FloatField>("minInitialAngularVelocityP2");
			addNextField<FloatField>("minInitialAngularVelocityP1");
			addNextField<FloatField>("maxInitialAngularVelocityP2");
			addNextField<FloatField>("maxInitialAngularVelocityP1");
		}
	}
	
	if (bezierOptions.velocityFeedbackScale) {
		addNextField<FloatField>("velocityFeedbackScaleP2");
		addNextField<FloatField>("velocityFeedbackScaleP1");
	}
	
	if (bezierOptions.maxParticles) {
		addNextField<FloatField>("maxParticlesP2");
		addNextField<FloatField>("maxParticlesP1");
	}
	
	if (bezierOptions.baseScale) {
		addNextField<FloatField>("baseScaleXP2");
		addNextField<FloatField>("baseScaleXP1");
		addNextField<FloatField>("baseScaleYP2");
		addNextField<FloatField>("baseScaleYP1");
		addNextField<FloatField>("baseScaleZP2");
		addNextField<FloatField>("baseScaleZP1");
	}
	
	if (bezierOptions.rotationDeg) {
		if (extendedEmitterParams) {
			addNextField<FloatField>("minRotationDegXP2");
			addNextField<FloatField>("minRotationDegXP1");
			addNextField<FloatField>("maxRotationDegXP2");
			addNextField<FloatField>("maxRotationDegXP1");
			addNextField<FloatField>("minRotationDegYP2");
			addNextField<FloatField>("minRotationDegYP1");
			addNextField<FloatField>("maxRotationDegYP2");
			addNextField<FloatField>("maxRotationDegYP1");
			addNextField<FloatField>("minRotationDegZP2");
			addNextField<FloatField>("minRotationDegZP1");
			addNextField<FloatField>("maxRotationDegZP2");
			addNextField<FloatField>("maxRotationDegZP1");
		} else {
			addNextField<FloatField>("rotationDegXP2");
			addNextField<FloatField>("rotationDegXP1");
			addNextField<FloatField>("rotationDegYP2");
			addNextField<FloatField>("rotationDegYP1");
			addNextField<FloatField>("rotationDegZP2");
			addNextField<FloatField>("rotationDegZP1");
		}
	}
	
	if (bezierOptions.colorScale) {
		addNextField<FloatField>("redScaleP2");
		addNextField<FloatField>("redScaleP1");
		addNextField<FloatField>("greenScaleP2");
		addNextField<FloatField>("greenScaleP1");
		addNextField<FloatField>("blueScaleP2");
		addNextField<FloatField>("blueScaleP1");
		addNextField<FloatField>("alphaScaleP2");
		addNextField<FloatField>("alphaScaleP1");
	}
	
	for (long long index = 0; index < numForcePoints; index++) {
		std::string forcePointName = "forcePoint" + std::to_string(index + 1);
		if (bezierOptions.forcePointPosition) {
			addNextField<FloatField>(forcePointName + "PositionXP2");
			addNextField<FloatField>(forcePointName + "PositionXP1");
			addNextField<FloatField>(forcePointName + "PositionYP2");
			addNextField<FloatField>(forcePointName + "PositionYP1");
			addNextField<FloatField>(forcePointName + "PositionZP2");
			addNextField<FloatField>(forcePointName + "PositionZP1");
		}
	}
	
	for (long long index = 0; index < numForcePoints; index++) {
		std::string forcePointName = "forcePoint" + std::to_string(index + 1);
		if (bezierOptions.forcePointScale) {
			addNextField<FloatField>(forcePointName + "MagnitudeP2");
			addNextField<FloatField>(forcePointName + "MagnitudeP1");
			addNextField<FloatField>(forcePointName + "RadiusP2");
			addNextField<FloatField>(forcePointName + "RadiusP1");
		}
	}
}

PsbInterpreter::Event::Event(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(0x148);
	addNextField<IntField>("time");
	
	auto type = addNextField<EventTypeField>("type");
	if (type != nullptr) {
		switch (type->getValue()) {
		case EventType::SetLoopTimeline:
			addNextField<StringField>("timeline name?", 0x100);
			addNextField<IntField>("loopStatus");
			break;
		case EventType::ResetTimeline:
			addNextField<StringField>("timeline name?", 0x100);
			break;
		case EventType::ActivateEmitter:
			addNextField<StringField>("emitterName", 0x100);
			break;
		case EventType::DisableEmitterSpawns:
			addNextField<StringField>("emitterName", 0x100);
			break;
		case EventType::RestartEmitter:
			addNextField<StringField>("emitterName", 0x100);
			break;
		case EventType::PauseEmitter:
			addNextField<StringField>("emitterName", 0x100);
			break;
		case EventType::DisableEmitterParticles:
			addNextField<StringField>("emitterName", 0x100);
			break;
		default:
			addNextField<StringField>("argument1", 0x100);
			addNextField<IntField>("argument2");
			break;
		}
	}
	addNextField<StringField>("unknown type 1", 0x148 - curSize, false);
}

PsbInterpreter::SubeffectPlacement::SubeffectPlacement(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(0x44);
	addNextField<TransformField>("transform");
	addNextField<FloatField>("scale");
}

PsbInterpreter::EmitterVarianceParams::EmitterVarianceParams(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(0x10c);
	
	addNextField<StringField>("name", 0x100);
	addNextField<FloatField>("maxSpaceVarianceMagnitude");
	addNextField<FloatField>("maxTimeVarianceMagnitude");
	
	auto numChildren = addNextField<IntField>("numChildren");
	if (numChildren != nullptr && numChildren->getValue() > 0) {
		takeOwnership(numChildren->getValue() * 4);
		addNextField<ArrayField<IntPointerField>>("childOffsets", numChildren->getValue(), numChildren->getValue() * 4, absoluteOffset);
	}
	
	//The following line is commented out pending further research into when to stop. If a psb containing this type is found, please contact me.
	//dynamic_cast<PsbInterpreter*>(interpreter)->addEmitterVarianceParams(absoluteOffset + curSize);
	setFailed();
}

PsbInterpreter::PsbExtraNode::PsbExtraNode(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) : 
	GenericStructure(interpreter, parent, absoluteOffset) 
{
	takeOwnership(4);
	auto childType = addNextField<ChildTypeField>("childType");
	if (childType == nullptr) {
		return;
	}
	
	switch (childType->getValue()) {
	case StartFlags:
		takeOwnership(4);
		addNextField<EmitterFlagsField>("startFlags");
		break;
	case TextureScroll:
		takeOwnership(0x10);
		addNextField<Point2FField>("emitterTimeScroll");
		addNextField<Point2FField>("particleAgeScroll");
		break;
	case SubemitterIndices: 
	{
		takeOwnership(0x4);
		auto numSubemitters = addNextField<IntField>("numSubemitters");
		
		if (numSubemitters != nullptr && numSubemitters->getValue() > 0) {
			takeOwnership(numSubemitters->getValue() * 4);
			addNextField<ArrayField<IntField>>("subemitterIndices", numSubemitters->getValue(), numSubemitters->getValue() * 4);
		}
		break;
	}
	case Type0x3:
		takeOwnership(0x4);
		addNextField<StringField>("unknown type 1", 4, false);
		break;
	case End:
		return;
	case Invalid:
		return;
	}
	
	dynamic_cast<PsbInterpreter*>(interpreter)->addPsbExtraNode(absoluteOffset + curSize);
}

PsbInterpreter::PsbExtraNode::ChildTypeField::ChildTypeField(BinaryFileInterpreter* interpreter, GenericField* parent, long long absoluteOffset) :
	IntField(interpreter, parent, absoluteOffset) 
{
	switch (IntField::getValue()) {
	case 0:
		value = StartFlags;
		break;
	case 1:
		value = TextureScroll;
		break;
	case 2:
		value = SubemitterIndices;
		break;
	case 3:
		value = Type0x3;
		break;
	case -1:
		value = End;
		break;
	default:
		setFailed();
		value = Invalid;
		break;
	}
}

void PsbInterpreter::PsbExtraNode::ChildTypeField::printJson(std::ostream& out, std::string prefix) {
	out << "\"";
	switch (value) {
	case StartFlags:
		out << "StartFlags";
		break;
	case TextureScroll:
		out << "TextureScroll";
		break;
	case SubemitterIndices:
		out << "SubemitterIndices";
		break;
	case Type0x3:
		out << "Type0x3";
		break;
	case End:
		out << "End";
		break;
	case Invalid:
		out << "Invalid";
		break;
	}
	out << "\"";
}

std::shared_ptr<AbstractPointerField> PsbInterpreter::addPointerField(GenericStructure* structure, std::string name, long long pointerOffset) {
	if (useLongLongPointers) {
		structure->pad(8);
		return structure->addNextField<LongLongPointerField>(name, pointerOffset);
	} else {
		structure->pad(4);
		return structure->addNextField<IntPointerField>(name, pointerOffset);
	}
}

std::shared_ptr<AbstractPointerField> PsbInterpreter::addPointerField(GenericStructure* structure, std::string name) {
	return addPointerField(structure, name, structure->getAbsoluteOffset());
}

void PsbInterpreter::addPsbNode(long long absoluteOffset) {
	numPsbNodes++;
	fileStructure.addField<PsbNode>("psbNode" + std::to_string(numPsbNodes), absoluteOffset);
}

void PsbInterpreter::addPsbExtraNode(long long absoluteOffset) {
	numPsbExtraNodes++;
	fileStructure.addField<PsbExtraNode>("psbExtraNode" + std::to_string(numPsbExtraNodes), absoluteOffset);
}



