class CAimBot;
class CAimBot
{
public:
	void Trigger(struct usercmd_s *cmd);
	void Run(struct usercmd_s *cmd);

	DWORD dwReactionTime;

	float m_flCurrentFOV;

	bool TriggerKeyStatus;

	// Debug / state of the last trigger evaluation.
	float m_flTriggerTraceFraction = 1.0f;
	int m_iTriggerTarget = 0;
private:
	void LegitAimbot(struct usercmd_s *cmd);

	DWORD m_dwTriggerStart = 0;
};
extern CAimBot g_AimBot;

void SmoothAimAngles(QAngle MyViewAngles, QAngle AimAngles, QAngle &OutAngles, float Smoothing, bool bSpiral, float SpiralX, float SpiralY);