// cl: /O2 /MD
// cl-arch: x87
#include <stdlib.h>
#include "WWMath/Vector3.h"
#include <float.h>
#include <math.h>
#include "WWMath/wwmath.h"

#define WWMATH_FLOAT_MAX	(FLT_MAX)

const int ARC_TABLE_SIZE = 1024;
const int SIN_TABLE_SIZE = 1024;

float _FastAcosTable[ARC_TABLE_SIZE];
float _FastAsinTable[ARC_TABLE_SIZE];
float _FastSinTable[SIN_TABLE_SIZE];
float _FastInvSinTable[SIN_TABLE_SIZE];
// Generated from the ledger; map snapshot c591f7146f88c8a8248ebb8ae22f0c978c22aed463db64e05ef57ff0dfae99cc
// object=O00711AD0 name-evidence=L
// Extents and edges are hypotheses; byte verification alone does not establish original TU boundaries.
// FUNCTION: BFME2 0x00711AD0 size=180 name=?Init@WWMath@@SAXXZ evidence=N:ledger tier=B hypothesis:mm1-fragment-path-elsewhere
void WWMath::Init(void)
{
	int a;
	for (a = 0; a < ARC_TABLE_SIZE; ++a)
	{
		float cv = float(a - ARC_TABLE_SIZE / 2) * (1.0f / (ARC_TABLE_SIZE / 2));
		_FastAcosTable[a] = acos(cv);
		_FastAsinTable[a] = asin(cv);
	}

	for (a = 0; a < SIN_TABLE_SIZE; ++a)
	{
		float cv = (float)a * 2.0f * WWMATH_PI / SIN_TABLE_SIZE;
		_FastSinTable[a] = sin(cv);

		if (a > 0)
			_FastInvSinTable[a] = 1.0f / _FastSinTable[a];
		else
			_FastInvSinTable[a] = WWMATH_FLOAT_MAX;
	}
}
// FUNCTION: BFME2 0x00711B90 size=26 name=?Random_Float@WWMath@@SAMXZ evidence=N:ledger tier=B hypothesis:mm1-fragment-path-elsewhere
Real WWMath::Random_Float(void)
{
	return (Real)(rand() & 0xFFF) / 4095.0f;
}
