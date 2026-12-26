inline void LHPoint::SetToLandAltitude()
{
	y = LH3DIsland::GetAltitude(LH3DMapCoords(x, z));
}
