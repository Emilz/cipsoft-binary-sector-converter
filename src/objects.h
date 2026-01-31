#ifndef OBJECTS_FILE_H
#define OBJECTS_FILE_H

#include <cstdint>
#include <vector>
#include <string>
#include <stdexcept>
#include <bitset>

#include "logger.h"

const int MAXIMUM_OBJECTS = 5100;
const int MAXIMUM_SPECIAL_OBJECTS = 49;

const int INVALID_INSTANCE_ATTRIBUTE_OFFSET = -1;

enum ObjectFlags : int {
	OBJECT_FLAG_NONE = -1,

	BANK = 0,
	CLIP = 1,
	BOTTOM = 2,
	TOP = 3,
	CONTAINER = 4,
	CHEST = 5,
	CUMULATIVE = 6,
	USEEVENT = 7,
	CHANGEUSE = 8,
	FORCEUSE = 9,
	MULTIUSE = 10,
	DISTUSE = 11,
	MOVEMENTEVENT = 12,
	COLLISIONEVENT = 13,
	SEPARATIONEVENT = 14,
	KEY = 15,
	KEYDOOR = 16,
	NAMEDOOR = 17,
	LEVELDOOR = 18,
	QUESTDOOR = 19,
	BED = 20,
	FOOD = 21,
	RUNE = 22,
	INFORMATION = 23,
	TEXT = 24,
	WRITE = 25,
	WRITEONCE = 26,
	LIQUIDCONTAINER = 27,
	LIQUIDSOURCE = 28,
	LIQUIDPOOL = 29,
	TELEPORTABSOLUTE = 30,
	TELEPORTRELATIVE = 31,
	UNPASS = 32,
	UNMOVE = 33,
	UNTHROW = 34,
	UNLAY = 35,
	AVOID = 36,
	MAGICFIELD = 37,
	RESTRICTLEVEL = 38,
	RESTRICTPROFESSION = 39,
	TAKE = 40,
	HANG = 41,
	HOOKSOUTH = 42,
	HOOKEAST = 43,
	ROTATE = 44,
	DESTROY = 45,
	CLOTHES = 46,
	SKILLBOOST = 47,
	PROTECTION = 48,
	LIGHT = 49,
	ROPESPOT = 50,
	CORPSE = 51,
	EXPIRE = 52,
	EXPIRESTOP = 53,
	WEAROUT = 54,
	WEAPON = 55,
	SHIELD = 56,
	BOW = 57,
	THROW = 58,
	WAND = 59,
	AMMO = 60,
	ARMOR = 61,
	HEIGHT = 62,
	DISGUISE = 63,
	SHOWDETAIL = 64,
	SPECIALOBJECT = 65,

    OBJECT_FLAG_COUNT = 66
};

enum ObjectInstanceAttributes : int {
	CONTENT = 0,
	CHESTQUESTNUMBER = 1,
	AMOUNT = 2,
	KEYNUMBER = 3,
	KEYHOLENUMBER = 4,
	DOORLEVEL = 5,
	DOORQUESTNUMBER = 6,
	DOORQUESTVALUE = 7,
	CHARGES = 8,
	TEXTSTRING = 9,
	EDITOR = 10,
	CONTAINERLIQUIDTYPE = 11,
	POOLLIQUIDTYPE = 12,
	ABSTELEPORTDESTINATION = 13,
	RESPONSIBLE = 14,
	REMAININGEXPIRETIME = 15,
	SAVEDEXPIRETIME = 16,
	REMAININGUSES = 17,

	OBJECT_INSTANCE_ATTRIBUTE_COUNT = 18
};

static ObjectFlags ObjectInstanceAttributeFlags[OBJECT_INSTANCE_ATTRIBUTE_COUNT] = {
	CONTAINER,				// CONTENT
	CHEST,					// CHESTQUESTNUMBER
	CUMULATIVE,				// AMOUNT
	KEY,					// KEYNUMBER
	KEYDOOR,				// KEYHOLENUMBER
	LEVELDOOR,				// DOORLEVEL
	QUESTDOOR,				// DOORQUESTNUMBER
	QUESTDOOR,				// DOORQUESTVALUE
	RUNE,					// CHARGES
	TEXT,					// TEXTSTRING
	TEXT,					// EDITOR
	LIQUIDCONTAINER,		// CONTAINERLIQUIDTYPE
	LIQUIDPOOL,				// POOLLIQUIDTYPE
	TELEPORTABSOLUTE,		// ABSTELEPORTDESTINATION
	MAGICFIELD,				// RESPONSIBLE
	EXPIRE,					// REMAININGEXPIRETIME
	EXPIRESTOP,				// SAVEDEXPIRETIME
	WEAROUT,				// REMAININGUSES
};

static const char ObjectInstanceAttributeNames[OBJECT_INSTANCE_ATTRIBUTE_COUNT][30] = {
	"Content",						// CONTENT
	"ChestQuestNumber",				// CHESTQUESTNUMBER
	"Amount",						// AMOUNT
	"KeyNumber",					// KEYNUMBER
	"KeyholeNumber",				// KEYHOLENUMBER
	"Level",						// DOORLEVEL
	"DoorQuestNumber",				// DOORQUESTNUMBER
	"DoorQuestValue",				// DOORQUESTVALUE
	"Charges",						// CHARGES
	"String",						// TEXTSTRING
	"Editor",						// EDITOR
	"ContainerLiquidType",			// CONTAINERLIQUIDTYPE
	"PoolLiquidType",				// POOLLIQUIDTYPE
	"AbsTeleportDestination",		// ABSTELEPORTDESTINATION
	"Responsible",					// RESPONSIBLE
	"RemainingExpireTime",			// REMAININGEXPIRETIME
	"SavedExpireTime",				// SAVEDEXPIRETIME
	"RemainingUses",				// REMAININGUSES
};


enum TypeAttributes : int {
	WAYPOINTS = 0,
	CAPACITY = 1,
	CHANGETARGET = 2,
	KEYDOORTARGET = 3,
	NAMEDOORTARGET = 4,
	LEVELDOORTARGET = 5,
	QUESTDOORTARGET = 6,
	NUTRITION = 7,
	INFORMATIONTYPE = 8,
	FONTSIZE = 9,
	MAXLENGTH = 10,
	MAXLENGTHONCE = 11,
	SOURCELIQUIDTYPE = 12,
	ABSTELEPORTEFFECT = 13,
	RELTELEPORTDISPLACEMENT = 14,
	RELTELEPORTEFFECT = 15,
	AVOIDDAMAGETYPES = 16,
	MINIMUMLEVEL = 17,
	PROFESSIONS = 18,
	WEIGHT = 19,
	ROTATETARGET = 20,
	DESTROYTARGET = 21,
	BODYPOSITION = 22,
	SKILLNUMBER = 23,
	SKILLMODIFICATION = 24,
	PROTECTIONDAMAGETYPES = 25,
	DAMAGEREDUCTION = 26,
	BRIGHTNESS = 27,
	LIGHTCOLOR = 28,
	CORPSETYPE = 29,
	TOTALEXPIRETIME = 30,
	EXPIRETARGET = 31,
	TOTALUSES = 32,
	WEAROUTTARGET = 33,
	WEAPONTYPE = 34,
	WEAPONATTACKVALUE = 35,
	WEAPONDEFENDVALUE = 36,
	SHIELDDEFENDVALUE = 37,
	BOWRANGE = 38,
	BOWAMMOTYPE = 39,
	THROWRANGE = 40,
	THROWATTACKVALUE = 41,
	THROWDEFENDVALUE = 42,
	THROWMISSILE = 43,
	THROWSPECIALEFFECT = 44,
	THROWEFFECTSTRENGTH = 45,
	THROWFRAGILITY = 46,
	WANDRANGE = 47,
	WANDMANACONSUMPTION = 48,
	WANDATTACKSTRENGTH = 49,
	WANDATTACKVARIATION = 50,
	WANDDAMAGETYPE = 51,
	WANDMISSILE = 52,
	AMMOTYPE = 53,
	AMMOATTACKVALUE = 54,
	AMMOMISSILE = 55,
	AMMOSPECIALEFFECT = 56,
	AMMOEFFECTSTRENGTH = 57,
	ARMORVALUE = 58,
	ELEVATION = 59,
	DISGUISETARGET = 60,
	MEANING = 61,

	TYPE_ATTRIBUTE_COUNT = 62
};


static const char TypeAttributeNames[TYPE_ATTRIBUTE_COUNT][30] = {
	"waypoints",					// WAYPOINTS
	"capacity",						// CAPACITY
	"changetarget",					// CHANGETARGET
	"keydoortarget",				// KEYDOORTARGET
	"namedoortarget",				// NAMEDOORTARGET
	"leveldoortarget",				// LEVELDOORTARGET
	"questdoortarget",				// QUESTDOORTARGET
	"nutrition",					// NUTRITION
	"informationtype",				// INFORMATIONTYPE
	"fontsize",						// FONTSIZE
	"maxlength",					// MAXLENGTH
	"maxlengthonce",				// MAXLENGTHONCE
	"sourceliquidtype",				// SOURCELIQUIDTYPE
	"absteleporteffect",			// ABSTELEPORTEFFECT
	"relteleportdisplacement",		// RELTELEPORTDISPLACEMENT
	"relteleporteffect",			// RELTELEPORTEFFECT
	"avoiddamagetypes",				// AVOIDDAMAGETYPES
	"minimumlevel",					// MINIMUMLEVEL
	"professions",					// PROFESSIONS
	"weight",						// WEIGHT
	"rotatetarget",					// ROTATETARGET
	"destroytarget",				// DESTROYTARGET
	"bodyposition",					// BODYPOSITION
	"skillnumber",					// SKILLNUMBER
	"skillmodification",			// SKILLMODIFICATION
	"protectiondamagetypes",		// PROTECTIONDAMAGETYPES
	"damagereduction",				// DAMAGEREDUCTION
	"brightness",					// BRIGHTNESS
	"lightcolor",					// LIGHTCOLOR
	"corpsetype",					// CORPSETYPE
	"totalexpiretime",				// TOTALEXPIRETIME
	"expiretarget",					// EXPIRETARGET
	"totaluses",					// TOTALUSES
	"wearouttarget",				// WEAROUTTARGET
	"weapontype",					// WEAPONTYPE
	"weaponattackvalue",			// WEAPONATTACKVALUE
	"weapondefendvalue",			// WEAPONDEFENDVALUE
	"shielddefendvalue",			// SHIELDDEFENDVALUE
	"bowrange",						// BOWRANGE
	"bowammotype",					// BOWAMMOTYPE
	"throwrange",					// THROWRANGE
	"throwattackvalue",				// THROWATTACKVALUE
	"throwdefendvalue",				// THROWDEFENDVALUE
	"throwmissile",					// THROWMISSILE
	"throwspecialeffect",			// THROWSPECIALEFFECT
	"throweffectstrength",			// THROWEFFECTSTRENGTH
	"throwfragility",				// THROWFRAGILITY
	"wandrange",					// WANDRANGE
	"wandmanaconsumption",			// WANDMANACONSUMPTION
	"wandattackstrength",			// WANDATTACKSTRENGTH
	"wandattackvariation",			// WANDATTACKVARIATION
	"wanddamagetype",				// WANDDAMAGETYPE
	"wandmissile",					// WANDMISSILE
	"ammotype",						// AMMOTYPE
	"ammoattackvalue",				// AMMOATTACKVALUE
	"ammomissile",					// AMMOMISSILE
	"ammospecialeffect",			// AMMOSPECIALEFFECT
	"ammoeffectstrength",			// AMMOEFFECTSTRENGTH
	"armorvalue",					// ARMORVALUE
	"elevation",					// ELEVATION
	"disguisetarget",				// DISGUISETARGET
	"meaning",						// MEANING
};

static ObjectFlags TypeAttributeFlags[TYPE_ATTRIBUTE_COUNT] = {
	BANK, 					// WAYPOINTS
	CONTAINER, 				// CAPACITY
	CHANGEUSE, 				// CHANGETARGET
	KEYDOOR, 				// KEYDOORTARGET
	NAMEDOOR, 				// NAMEDOORTARGET
	LEVELDOOR, 				// LEVELDOORTARGET
	QUESTDOOR, 				// QUESTDOORTARGET
	FOOD, 					// NUTRITION
	INFORMATION, 			// INFORMATIONTYPE
	TEXT, 					// FONTSIZE
	WRITE, 					// MAXLENGTH
	WRITEONCE, 				// MAXLENGTHONCE
	LIQUIDSOURCE, 			// SOURCELIQUIDTYPE
	TELEPORTABSOLUTE, 		// ABSTELEPORTEFFECT
	TELEPORTRELATIVE, 		// RELTELEPORTDISPLACEMENT
	TELEPORTRELATIVE, 		// RELTELEPORTEFFECT
	AVOID, 					// AVOIDDAMAGETYPES
	RESTRICTLEVEL, 			// MINIMUMLEVEL
	RESTRICTPROFESSION, 	// PROFESSIONS
	TAKE, 					// WEIGHT
	ROTATE, 				// ROTATETARGET
	DESTROY, 				// DESTROYTARGET
	CLOTHES, 				// BODYPOSITION
	SKILLBOOST, 			// SKILLNUMBER
	SKILLBOOST, 			// SKILLMODIFICATION
	PROTECTION, 			// PROTECTIONDAMAGETYPES
	PROTECTION, 			// DAMAGEREDUCTION
	LIGHT, 					// BRIGHTNESS
	LIGHT, 					// LIGHTCOLOR
	CORPSE, 				// CORPSETYPE
	EXPIRE, 				// TOTALEXPIRETIME
	EXPIRE, 				// EXPIRETARGET
	WEAROUT, 				// TOTALUSES
	WEAROUT, 				// WEAROUTTARGET
	WEAPON, 				// WEAPONTYPE
	WEAPON, 				// WEAPONATTACKVALUE
	WEAPON, 				// WEAPONDEFENDVALUE
	SHIELD, 				// SHIELDDEFENDVALUE
	BOW, 					// BOWRANGE
	BOW, 					// BOWAMMOTYPE
	THROW, 					// THROWRANGE
	THROW, 					// THROWATTACKVALUE
	THROW, 					// THROWDEFENDVALUE
	THROW, 					// THROWMISSILE
	THROW, 					// THROWSPECIALEFFECT
	THROW, 					// THROWEFFECTSTRENGTH
	THROW, 					// THROWFRAGILITY
	WAND, 					// WANDRANGE
	WAND, 					// WANDMANACONSUMPTION
	WAND, 					// WANDATTACKSTRENGTH
	WAND, 					// WANDATTACKVARIATION
	WAND, 					// WANDDAMAGETYPE
	WAND, 					// WANDMISSILE
	AMMO, 					// AMMOTYPE
	AMMO, 					// AMMOATTACKVALUE
	AMMO, 					// AMMOMISSILE
	AMMO, 					// AMMOSPECIALEFFECT
	AMMO, 					// AMMOEFFECTSTRENGTH
	ARMOR, 					// ARMORVALUE
	HEIGHT, 				// ELEVATION
	DISGUISE, 				// DISGUISETARGET
	BANK, 					// MEANING
};

static const char ObjectFlagNames[OBJECT_FLAG_COUNT][30] = {
	"bank",						// BANK
	"clip",						// CLIP
	"bottom",					// BOTTOM
	"top",						// TOP
	"container",				// CONTAINER
	"chest",					// CHEST
	"cumulative",				// CUMULATIVE
	"useevent",					// USEEVENT
	"changeuse",				// CHANGEUSE
	"forceuse",					// FORCEUSE
	"multiuse",					// MULTIUSE
	"distuse",					// DISTUSE
	"movementevent",			// MOVEMENTEVENT
	"collisionevent",			// COLLISIONEVENT
	"separationevent",			// SEPARATIONEVENT
	"key",						// KEY
	"keydoor",					// KEYDOOR
	"namedoor",					// NAMEDOOR
	"leveldoor",				// LEVELDOOR
	"questdoor",				// QUESTDOOR
	"bed",						// BED
	"food",						// FOOD
	"rune",						// RUNE
	"information",				// INFORMATION
	"text",						// TEXT
	"write",					// WRITE
	"writeonce",				// WRITEONCE
	"liquidcontainer",			// LIQUIDCONTAINER
	"liquidsource",				// LIQUIDSOURCE
	"liquidpool",				// LIQUIDPOOL
	"teleportabsolute",			// TELEPORTABSOLUTE
	"teleportrelative",			// TELEPORTRELATIVE
	"unpass",					// UNPASS
	"unmove",					// UNMOVE
	"unthrow",					// UNTHROW
	"unlay",					// UNLAY
	"avoid",					// AVOID
	"magicfield",				// MAGICFIELD
	"restrictlevel",			// RESTRICTLEVEL
	"restrictprofession",		// RESTRICTPROFESSION
	"take",						// TAKE
	"hang",						// HANG
	"hooksouth",				// HOOKSOUTH
	"hookeast",					// HOOKEAST
	"rotate",					// ROTATE
	"destroy",					// DESTROY
	"clothes",					// CLOTHES
	"skillboost",				// SKILLBOOST
	"protection",				// PROTECTION
	"light",					// LIGHT
	"ropespot",					// ROPESPOT
	"corpse",					// CORPSE
	"expire",					// EXPIRE
	"expirestop",				// EXPIRESTOP
	"wearout",					// WEAROUT
	"weapon",					// WEAPON
	"shield",					// SHIELD
	"bow",						// BOW
	"throw",					// THROW
	"wand",						// WAND
	"ammo",						// AMMO
	"armor",					// ARMOR
	"height",					// HEIGHT
	"disguise",					// DISGUISE
	"showdetail",				// SHOWDETAIL
	"special",					// SPECIALOBJECT
};

int FlagFromString(std::string name);
int FlagFromObjectInstanceAttribute(ObjectInstanceAttributes objectInstanceAttribute);

std::string ObjectInstanceAttributeToString(ObjectInstanceAttributes attribute);

int TypeAttributeFromString(std::string name);

class Object {
public:
	Object() : typeID(0), flags(0) {
		for (int i = 0; i < OBJECT_INSTANCE_ATTRIBUTE_COUNT; ++i) {
			instanceAttributeOffsets[i] = INVALID_INSTANCE_ATTRIBUTE_OFFSET;
		}

		for (int i = 0; i < TYPE_ATTRIBUTE_COUNT; ++i) {
			typeAttributes[i] = -1;
		}
	}

	void setTypeID(uint32_t id) {
		typeID = id;
	}


	void setName(const std::string& objName) {
		name = objName;
	}

	void setDescription(const std::string& desc) {
		description = desc;
	}

	void setFlag(int flag) {
		flags.set(static_cast<size_t>(flag));
	}

	bool hasFlag(int flag) const {
		return flags.test(static_cast<size_t>(flag));
	}

	void setTypeAttribute(TypeAttributes attribute, int32_t value) {
		if (attribute < 0 || attribute >= TYPE_ATTRIBUTE_COUNT) {
			return;
		}

		typeAttributes[attribute] = value;
	}

	uint32_t getTypeAttribute(TypeAttributes attribute) const {
		if (attribute < 0 || attribute >= TYPE_ATTRIBUTE_COUNT) {
			return -1;
		}
		return typeAttributes[attribute];
	}

	void setInstanceAttributeOffset(ObjectInstanceAttributes attribute, int offset) {
		if (attribute < 0 || attribute >= OBJECT_INSTANCE_ATTRIBUTE_COUNT) {
			return;
		}

		hasSetAnyInstanceAttributesOffset = true;
		instanceAttributeOffsets[attribute] = offset;
	}

	int getInstanceAttributeOffset(ObjectInstanceAttributes attribute) const {
		if (attribute < 0 || attribute >= OBJECT_INSTANCE_ATTRIBUTE_COUNT) {
			return INVALID_INSTANCE_ATTRIBUTE_OFFSET;
		}

		if (!hasFlag(FlagFromObjectInstanceAttribute(attribute))) {

			if (attribute != CONTENT || !hasFlag(CHEST)) {
				return INVALID_INSTANCE_ATTRIBUTE_OFFSET;
			}
		}

		return instanceAttributeOffsets[attribute];
	}

	bool hasInstanceAttributes() const {
		return hasSetAnyInstanceAttributesOffset;
	}

	bool hasInstanceAttribute(ObjectInstanceAttributes attribute) const {
		return getInstanceAttributeOffset(attribute) != INVALID_INSTANCE_ATTRIBUTE_OFFSET;
    }

	uint32_t typeID;

	std::string name;
	std::string description;

	std::bitset<OBJECT_FLAG_COUNT> flags;
	int instanceAttributeOffsets[OBJECT_INSTANCE_ATTRIBUTE_COUNT];
	int32_t typeAttributes[TYPE_ATTRIBUTE_COUNT];

	bool hasSetAnyInstanceAttributesOffset = false;
};


class Objects {
public:
	Objects();
	~Objects() = default;

	void loadFromFile(Logger& logger, const std::string& fileNamePath);
	const Object& getObjectByTypeID(uint32_t typeID) const {
		if (typeID == 0 || typeID >= MAXIMUM_OBJECTS) {
			throw std::out_of_range("Objects::getObjectByTypeID() out of range");
		}
		return objects[typeID];
	}

private:
	std::vector<Object> objects;
	std::vector<Object> specialObjects;

};


#endif