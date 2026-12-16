inline void LHCoord::AddMSWindowOffset()
{
	Add(LHSys::GetScreen().GetMSWindowClientOffset().X(), LHSys::GetScreen().GetMSWindowClientOffset().Y());
}
