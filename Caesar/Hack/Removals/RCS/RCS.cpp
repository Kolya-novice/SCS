#include "../../../Required.h"
#include "../../../Config.h"

extern Config config;
CRCS g_RCS;

void CRCS::Reset()
{
	m_flLastPunch[0] = 0.0f;
	m_flLastPunch[1] = 0.0f;
}

// Recoil control system: the engine adds the punch angle to the view, so the
// bullets climb while spraying.  Subtracting the *new* part of the punch from
// the command angles keeps the aim on the same spot without touching the start
// of the spray, where the recoil is still small.  Working on the delta keeps
// the compensation correct even when the aim is moved while firing.
void CRCS::CL_CreateMove(struct usercmd_s *cmd)
{
	if (!config.rcs.enabled || !g_Local.bAlive || !IsCurWeaponGun() || config.norecoil)
	{
		// Remember the current punch so the next engaged shot does not apply a
		// jump compensation for recoil that happened while RCS was inactive.
		m_flLastPunch[0] = g_Local.vPunchangle[0];
		m_flLastPunch[1] = g_Local.vPunchangle[1];
		return;
	}

	const bool bFiring = (cmd->buttons & IN_ATTACK) != 0;

	if (config.rcs.only_while_firing && !bFiring)
	{
		m_flLastPunch[0] = g_Local.vPunchangle[0];
		m_flLastPunch[1] = g_Local.vPunchangle[1];
		return;
	}

	const float flPunchPitch = g_Local.vPunchangle[0];
	const float flPunchYaw = g_Local.vPunchangle[1];

	const float flDeltaPitch = flPunchPitch - m_flLastPunch[0];
	const float flDeltaYaw = flPunchYaw - m_flLastPunch[1];

	m_flLastPunch[0] = flPunchPitch;
	m_flLastPunch[1] = flPunchYaw;

	if (fabsf(flDeltaPitch) < 0.001f && fabsf(flDeltaYaw) < 0.001f)
		return;

	const float flStrength = std::max(0.0f, std::min(config.rcs.strength, 100.0f)) / 100.0f;
	const float flSpeed = std::max(1.0f, std::min(config.rcs.speed, 100.0f)) / 100.0f;

	// The game adds the punch angle twice to the aim direction (the same factor
	// the aimbot and the no-recoil feature use), so compensate with the same 2x.
	const float flScale = flStrength * flSpeed * 2.0f;

	if (flScale <= 0.0f)
		return;

	g_Utils.FixMoveStart(cmd);

	cmd->viewangles[0] -= flDeltaPitch * flScale;
	cmd->viewangles[1] -= flDeltaYaw * flScale;

	g_Utils.FixMoveEnd(cmd);
}
