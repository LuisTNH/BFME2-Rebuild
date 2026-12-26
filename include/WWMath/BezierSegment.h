#pragma once
#include "Common/Coord3D.h"
// The four-point segment copied at 0x0055A246; original type name unknown.
class Rva0055A246
{
public:
 Rva0055A246();
 Rva0055A246(const Rva0055A246 &);
 Rva0055A246(Coord3D cp[4]);
 void rva0055A0DD(float,Coord3D *) const;
 void rva0055A40C(float,Rva0055A246 &,Rva0055A246 &) const;
 float rva0055A627(float) const;
 void rva0055A7DB(int,void *);
 Coord3D m_points[4]; // 0x00
};
// SIZE 0x30
