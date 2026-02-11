#include "slaveinfo.h"

// This file is intentionally minimal as SlaveInfo is primarily a data structure
// Most functionality is implemented inline in the header file

// Register meta types for Qt (must be done in a .cpp file)
static int slaveInfoMetaTypeId = qRegisterMetaType<SlaveInfo>("SlaveInfo");
static int ethercatStateMetaTypeId = qRegisterMetaType<EtherCATState>("EtherCATState");
