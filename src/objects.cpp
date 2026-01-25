#include "objects.h"
#include "readscriptfile.h"
#include "stringutils.h"

int FlagFromString(std::string name){
    int flag = -1;
    const std::string nameLower = strLower(name);

    for (int i = 0; i < OBJECT_FLAG_COUNT; ++i) {
        if (nameLower == ObjectFlagNames[i]) {
            flag = i;
            break;
        }
    }
    return flag;
}

int FlagFromObjectInstanceAttribute(ObjectInstanceAttributes objectInstanceAttribute) {
    int flag = -1;

    if (objectInstanceAttribute < 0 || objectInstanceAttribute >= OBJECT_INSTANCE_ATTRIBUTE_COUNT) {
        return flag;
    }

    return ObjectInstanceAttributeFlags[objectInstanceAttribute];
}

std::string ObjectInstanceAttributeToString(ObjectInstanceAttributes attribute) {
    if (attribute < 0 || attribute >= OBJECT_INSTANCE_ATTRIBUTE_COUNT) {
        return "";
    }
    return strUpper(ObjectInstanceAttributeNames[attribute]);
}

int TypeAttributeFromString(std::string name) {
    int typeAttribute = -1;
    const std::string nameLower = strLower(name);

    for (int i = 0; i < TYPE_ATTRIBUTE_COUNT; i += 1) {
        if (nameLower == TypeAttributeNames[i]) {
            typeAttribute = i;
            break;
        }
    }
    return typeAttribute;
}

Objects::Objects(const std::string& fileNamePath) : 
    objects(MAXIMUM_OBJECTS), specialObjects(MAXIMUM_SPECIAL_OBJECTS) {
    loadFromFile(fileNamePath);
}

void Objects::loadFromFile(const std::string& fileNamePath) {
    ReadScriptFile scriptFile;

    scriptFile.open(fileNamePath);
    int32_t typeID = -1;

    while (true) {
        scriptFile.nextToken();

        if (scriptFile.Token == TOKEN_ENDOFFILE) {
            break;
        }

        if (scriptFile.Token != TOKEN_IDENTIFIER) {
            scriptFile.error("Expected identifier number");
        }

        const std::string identifier = strLower(scriptFile.getIdentifier());
        scriptFile.readSymbol('=');

        if (identifier == "typeid") {
            typeID = scriptFile.readNumber();
            if (typeID >= MAXIMUM_OBJECTS) {
                throw std::runtime_error("Object typeID " + std::to_string(typeID) + " exceeds maximum allowed " + std::to_string(MAXIMUM_OBJECTS - 1));
            }

            auto& object = objects[typeID];
            object.setTypeID(typeID);

            continue;
        }

        if (typeID == -1) {
            scriptFile.error("typeID must be defined before other attributes");
        }

        if (typeID >= MAXIMUM_OBJECTS) {
            throw std::runtime_error("Object typeID " + std::to_string(typeID) + " exceeds maximum allowed " + std::to_string(MAXIMUM_OBJECTS - 1));
        }

        auto& object = objects[typeID];

        if (identifier == "name") {
            const std::string name = scriptFile.readString();
            object.setName(name);

            continue;
        }

        if (identifier == "description") {
            const std::string name = scriptFile.readString();
            object.setDescription(name);

            continue;
        }
        
        if (identifier == "flags") {
            scriptFile.readSymbol('{');

            while (true) {
                scriptFile.nextToken();
                if (scriptFile.Token == TOKEN_SPECIAL && scriptFile.getSpecial() == '}') {
                    break;
                }

                if (scriptFile.Token == TOKEN_SPECIAL && scriptFile.getSpecial() == ',') {
                    continue;
                }

                const std::string flagName = scriptFile.getIdentifier();
                int flag = FlagFromString(flagName);
                if (flag == -1) {
                    scriptFile.error("unknown flag " + flagName);
                }

                object.setFlag(flag);
            }

            // depending if the object has a given flag, it will have offsets
            // the offsets means the order of the instanceAttributeFlags in a serialized way.
            // For instance: object has flags DOORLEVEL and RESPONSIBLE (DOORLEVEL is a lower value index of RESPONSIBLE)
            // so the offset for DOORLEVEL will be 0, the offset for RESPONSIBLE will be 1
            // this way, in a serialization, the first data to be read will be the value for DOORLEVEL, the second data will be the value for RESPONSIBLE
            // this is useful for reading data, so when I query to read the value of DOORLEVEL, I will get its offset, then read it properly
            int instanceAttributeCount = 0;
            for (int i = 0; i < OBJECT_INSTANCE_ATTRIBUTE_COUNT; ++i) {
                const ObjectInstanceAttributes instanceAttribute = static_cast<ObjectInstanceAttributes>(i);
                const int instanceAttributeFlag = FlagFromObjectInstanceAttribute(instanceAttribute);

                if (object.hasFlag(instanceAttributeFlag) || (i == CONTENT && object.hasFlag(CHEST))) {
                    object.setInstanceAttributeOffset(instanceAttribute, instanceAttributeCount);
                    instanceAttributeCount++;
                }
            }
            continue;
        }

        if (identifier == "attributes") {
            scriptFile.readSymbol('{');

            while (true) {
                scriptFile.nextToken();
                if (scriptFile.Token == TOKEN_SPECIAL && scriptFile.getSpecial() == '}') {
                    break;
                }

                if (scriptFile.Token == TOKEN_SPECIAL && scriptFile.getSpecial() == ',') {
                    continue;
                }
            
                const std::string attributeName = scriptFile.getIdentifier();
                int attribute = TypeAttributeFromString(attributeName);
                if (attribute == -1) {
                    scriptFile.error("unknown attribute " + attributeName);
                }

                scriptFile.readSymbol('=');
                TypeAttributes typeAttribute = static_cast<TypeAttributes>(attribute);
                int32_t value = static_cast<int32_t>(scriptFile.readNumber());
                object.setTypeAttribute(typeAttribute, value);

                if (typeAttribute == MEANING) {
                    if (value == 0 || value >= MAXIMUM_SPECIAL_OBJECTS) {
                        scriptFile.error("unknown meaning " + std::to_string(value));
                    }

                    auto& specialObject = specialObjects[value];
                    if (specialObject.typeID != 0) {
                        scriptFile.error("meaning " + std::to_string(value) + " already assigned to another object");
                    }

                    specialObject.setTypeID(value);
                }
            }
            continue;
        }
        else {
            scriptFile.error("Unknown identifier: " + identifier);
        }
    
    }


    scriptFile.close();
}