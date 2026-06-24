#pragma once
#include <Arduino.h>
#include "../../include/types.h"

InitResult initLDRs();
LDRData    readLDRs();
void       resetBaseline();
bool       isBaselineValid();