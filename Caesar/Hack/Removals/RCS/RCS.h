#pragma once

class CRCS;
class CRCS
{
public:
	void CL_CreateMove(struct usercmd_s *cmd);
	void Reset();

private:
	float m_flLastPunch[2] = { 0.0f, 0.0f };
};

extern CRCS g_RCS;
