#ifndef BW1_DECOMP_MAGIC_SYS_PHASE_INCLUDED_H
#define BW1_DECOMP_MAGIC_SYS_PHASE_INCLUDED_H

class MagicSysPhase
{
public:
	// BW1W120 0068f710 BW1M119 014188a0
	static float GetPhase();
	// BW1W120 0068f720 BW1M119 01418820
	static float GetTimeSincePhaseAt(float phase);
};

#endif /* BW1_DECOMP_MAGIC_SYS_PHASE_INCLUDED_H */
