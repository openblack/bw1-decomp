inline void LHCoord::AddMSWindowOffset()
{
	LHCoord offset;
	offset.x = LHSys::GetScreen().MsClientOffsetX;
	offset.y = LHSys::GetScreen().MsClientOffsetY;
	Add(offset.X(), offset.Y());
}
