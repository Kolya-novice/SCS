#include "../../Required.h"
#include "../../Config.h"

extern Config config;
CAimBot g_AimBot;

// UltimateAntiCheat flags players whose server-side angles change on every
// single frame (CheckShake: +1 on every change, -10 on an unchanged frame).
// Only send a new angle when it actually differs, and throttle it, so the
// frames in between stay identical and the detection counter decays.
static bool ShouldWriteAimAngles(const QAngle& aim, const usercmd_s* cmd)
{
	if (!config.uac_safe_angles)
		return true;

	float dPitch = fabsf(aim.x - cmd->viewangles[0]);
	float dYaw = fabsf(aim.y - cmd->viewangles[1]);

	if (dYaw > 180.0f)
		dYaw = 360.0f - dYaw;

	if (dPitch <= 0.05f && dYaw <= 0.05f)
		return false;

	static DWORD dwLastWrite = 0;
	const DWORD now = GetTickCount();

	if (now - dwLastWrite < 15)
		return false;

	dwLastWrite = now;
	return true;
}

void SmoothAimAngles(QAngle MyViewAngles, QAngle AimAngles, QAngle &OutAngles, float Smoothing, bool bSpiral, float SpiralX, float SpiralY)
{
	if (Smoothing < 1)
	{
		OutAngles = AimAngles;
		return;
	}

	OutAngles = AimAngles - MyViewAngles;

	OutAngles.Normalize();

	Vector vecViewAngleDelta(OutAngles);

	if (bSpiral && SpiralX != 0 && SpiralY != 0)
		vecViewAngleDelta += Vector(vecViewAngleDelta.y / SpiralX, vecViewAngleDelta.x / SpiralY, 0.0f);

	if (!std::isnan(Smoothing))
		vecViewAngleDelta /= Smoothing;

	OutAngles = MyViewAngles + vecViewAngleDelta;

	OutAngles.Normalize();
}

void CAimBot::Run(struct usercmd_s *cmd)
{
	LegitAimbot(cmd);
	Trigger(cmd);
}

void CAimBot::Trigger(struct usercmd_s *cmd)
{
	if (config.trigger_key > 0 && config.trigger_key < 255)
	{
		static DWORD dwTemporaryBlockTimer = 0;

		if (GetTickCount() - dwTemporaryBlockTimer > 200)
		{
			if (g_Menu.keys[config.trigger_key]) {
				TriggerKeyStatus = !TriggerKeyStatus;
				dwTemporaryBlockTimer = GetTickCount();
			}
		}

		if (!TriggerKeyStatus)
			return;
	}

	if (!IsCurWeaponGun() || !CanAttack())
		return;

	unsigned int m_iWeaponID = g_Local.weapon.m_iWeaponID;

	if (!config.legit[m_iWeaponID].trigger)
		return;

	if (config.trigger_only_zoomed && IsCurWeaponSniper() && g_Local.iFOV == DEFAULT_FOV)
		return;

	std::deque<unsigned int> Hitboxes;

	if (config.legit[m_iWeaponID].trigger_head)
	{
		Hitboxes.push_back(11);
	}

	if (config.legit[m_iWeaponID].trigger_chest)
	{
		Hitboxes.push_back(7);
		Hitboxes.push_back(8);
		Hitboxes.push_back(9);
		Hitboxes.push_back(10);
		Hitboxes.push_back(12);
		Hitboxes.push_back(17);
	}

	if (config.legit[m_iWeaponID].trigger_stomach)
	{
		Hitboxes.push_back(0);
	}

	if (Hitboxes.empty())
		return;

	float flAccuracy = config.legit[m_iWeaponID].trigger_accuracy;

	QAngle QAngles;

	g_Engine.GetViewAngles(QAngles);

	// The bullets are fired along the view angles plus the punch angle, which
	// the game adds twice (same factor the aimbot and no-recoil use).  Without
	// this the trigger ray drifts off the target during a spray.
	QAngles[0] += g_Local.vPunchangle[0] * 2.0f;
	QAngles[1] += g_Local.vPunchangle[1] * 2.0f;
	QAngles[2] = 0.0f;

	QAngles.Normalize();

	Vector vecForward, vecRight, vecUp, vecRandom;

	QAngles.AngleVectors(&vecForward, &vecRight, &vecUp);

	Vector vecAimDir = vecForward;

	if (flAccuracy > 1)//Recoil / Spread
	{
		g_NoSpread.GetSpreadXY(g_Local.weapon.random_seed, 1, vecRandom);

		vecAimDir = vecForward + (vecRight * vecRandom[0]) + (vecUp * vecRandom[1]);
	}

	vecAimDir.Normalize();

	int iTarget = 0;

	for (int id = 1; id <= g_Engine.GetMaxClients(); ++id)
	{
		if (id == g_Local.iIndex)
			continue;

		if (!g_Player[id].bAlive)
			continue;

		if (g_Player[id].bFriend)
			continue;

		if (!config.legit_teammates && g_Player[id].iTeam == g_Local.iTeam)
			continue;

		for (auto &&hitbox : Hitboxes)
		{
			if (!g_Utils.IsBoxIntersectingRay(g_PlayerExtraInfoList[id].vHitboxMin[hitbox], g_PlayerExtraInfoList[id].vHitboxMax[hitbox], g_Local.vEye, vecAimDir))
				continue;

			// The rays only test the boxes, so a wall or another player between
			// the eye and the hitbox has to be ruled out separately - otherwise
			// the trigger fires at targets that cannot be hit.  If the hitbox was
			// already confirmed visible by the per-frame visibility pass the extra
			// trace is skipped.
			const bool bKnownVisible = g_PlayerExtraInfoList[id].bHitboxVisible[hitbox];

			if (!config.legit[m_iWeaponID].trigger_penetration && !bKnownVisible)
			{
				const float flDistance = (g_Player[id].vOrigin - g_Local.vEye).Length() + 72.0f;
				// Start ahead of the eye: a trace starting inside the own player
				// hull reports startsolid at fraction 0 and would block everything.
				Vector vecStart = g_Local.vEye + vecAimDir * 8.0f;
				Vector vecEnd = g_Local.vEye + vecAimDir * flDistance;

				pmtrace_t tr;

				g_Engine.pEventAPI->EV_SetTraceHull(2);
				g_Engine.pEventAPI->EV_PlayerTrace(vecStart, vecEnd, PM_GLASS_IGNORE, g_Local.iIndex, &tr);

				const int iHit = g_Engine.pEventAPI->EV_IndexFromTrace(&tr);

				m_flTriggerTraceFraction = tr.fraction;

				if (!tr.startsolid && tr.fraction < 1.0f && iHit != id)
					continue;
			}
			else {
				m_flTriggerTraceFraction = 1.0f;
			}

			iTarget = id;
			break;
		}

		if (iTarget > 0)
			break;
	}

	if (iTarget <= 0)
	{
		m_iTriggerTarget = 0;
		m_dwTriggerStart = 0;
		return;
	}

	// Reaction time: the trigger only fires after the crosshair stayed on the
	// target long enough, so a quick flick over a hitbox does not shoot.
	if (config.trigger_delay > 0)
	{
		if (m_iTriggerTarget != iTarget || m_dwTriggerStart == 0)
		{
			m_iTriggerTarget = iTarget;
			m_dwTriggerStart = GetTickCount();
			return;
		}

		if (GetTickCount() - m_dwTriggerStart < static_cast<DWORD>(config.trigger_delay))
			return;
	}
	else
	{
		m_iTriggerTarget = iTarget;
	}

	m_dwTriggerStart = GetTickCount();

	cmd->buttons |= IN_ATTACK;
}

void CAimBot::LegitAimbot(struct usercmd_s *cmd)
{
	static DWORD dwBlockAttack = 0;

	static float flSpeedSpiralX = 1.3;
	static float flSpeedSpiralY = 3.7;

	m_flCurrentFOV = 0;

	if (!IsCurWeaponGun() || g_Local.weapon.m_iInReload || g_Local.weapon.m_iClip < 1 || g_Local.weapon.m_flNextAttack > 0.0)
		return;

	unsigned int iWeaponID = g_Local.weapon.m_iWeaponID;

	if (!config.legit[iWeaponID].aim)
		return;

	float flFOV = config.legit[iWeaponID].aim_fov;

	if (flFOV <= 0)
		return;

	float flSpeed = config.legit[iWeaponID].aim_speed_in_attack;

	if (config.legit[iWeaponID].aim_speed > 0 && !(cmd->buttons & IN_ATTACK))//Auto aim smooth
		flSpeed = config.legit[iWeaponID].aim_speed;

	if (flSpeed <= 0)
		return;

	std::deque<unsigned int> Hitboxes;

	if (config.legit[iWeaponID].aim_head)
		Hitboxes.push_back(11);

	if (config.legit[iWeaponID].aim_chest)
	{
		Hitboxes.push_back(7);
		Hitboxes.push_back(8);
		Hitboxes.push_back(9);
		Hitboxes.push_back(10);
		Hitboxes.push_back(12);
		Hitboxes.push_back(17);
	}

	if (config.legit[iWeaponID].aim_stomach)
		Hitboxes.push_back(0);

	if (Hitboxes.empty())
		return;

	float flReactionTime = config.legit[iWeaponID].aim_reaction_time;

	if (flReactionTime > 0 && GetTickCount() - dwReactionTime < flReactionTime)
		return;

	float flSpeedScaleFov = config.legit[iWeaponID].aim_speed_scale_fov;

	bool bSpeedSpiral = config.legit[iWeaponID].aim_humanize;

	if (!g_Local.vPunchangle.IsZero2D())
		bSpeedSpiral = false;

	float flRecoilCompensationPitch = 0.02f * config.legit[iWeaponID].aim_recoil_compensation_pitch;
	float flRecoilCompensationYaw = 0.02f * config.legit[iWeaponID].aim_recoil_compensation_yaw;

	int iRecoilCompensationAfterShotsFired = static_cast<int>(config.legit[iWeaponID].aim_recoil_compensation_after_shots_fired);

	if (iRecoilCompensationAfterShotsFired > 0 && g_Local.weapon.m_iShotsFired <= iRecoilCompensationAfterShotsFired)
	{
		flRecoilCompensationPitch = 0;
		flRecoilCompensationYaw = 0;
	}

	float flBlockAttackAfterKill = config.block_attack_after_kill;

	float flAccuracy = config.legit[iWeaponID].aim_accuracy;

	float flPSilent = config.legit[iWeaponID].aim_psilent;

	Vector vecFOV = {};
	{
		QAngle QAngles(cmd->viewangles + g_Local.vPunchangle * 2);
		QAngles.Normalize();
		QAngles.AngleVectors(&vecFOV, NULL, NULL);
		vecFOV.Normalize();
	}
	
	m_flCurrentFOV = flFOV;

	unsigned int iTarget = 0;
	unsigned int iHitbox = 0;

	float flBestFOV = flFOV;

	for (int id = 1; id <= g_Engine.GetMaxClients(); ++id)
	{
		if (id == g_Local.iIndex)
			continue;

		if (!g_Player[id].bAlive)
			continue;

		if (!g_Player[id].bVisible)
			continue;

		if (g_Player[id].bFriend)
			continue;

		if (!config.legit_teammates && g_Player[id].iTeam == g_Local.iTeam)
			continue;

		for (auto &&hitbox : Hitboxes)
		{
			if (!g_PlayerExtraInfoList[id].bHitboxVisible[hitbox])
				continue;

			if (config.legit[iWeaponID].aim_head && (config.legit[iWeaponID].aim_chest || config.legit[iWeaponID].aim_stomach) && hitbox == 11 && (!(g_Local.weapon.m_iFlags & FL_ONGROUND) || g_Local.flVelocity > 140 || g_Local.weapon.m_iShotsFired > 5))
				continue;

			if (config.legit[iWeaponID].aim_chest && config.legit[iWeaponID].aim_stomach && hitbox != 0 && hitbox != 11 && (!(g_Local.weapon.m_iFlags & FL_ONGROUND) || g_Local.weapon.m_iShotsFired > 15))
				continue;

			float fov = vecFOV.AngleBetween(g_PlayerExtraInfoList[id].vHitbox[hitbox] - g_Local.vEye);

			if (fov < flBestFOV)
			{
				flBestFOV = fov;
				iTarget = id;
				iHitbox = hitbox;
			}
		}
	}

	if (iTarget > 0)
	{
		bool bAttack = false;
		bool bBlock = false;//Block IN_ATTACK?

		if (config.legit[iWeaponID].aim_quick_stop)
		{
			cmd->forwardmove = 0;
			cmd->sidemove = 0;
			cmd->upmove = 0;
		}

		QAngle QMyAngles, QAimAngles, QNewAngles, QSmoothAngles;

		Vector vAimOrigin = g_PlayerExtraInfoList[iTarget].vHitbox[iHitbox];

		g_Engine.GetViewAngles(QMyAngles);

		g_Utils.VectorAngles(vAimOrigin - g_Local.vEye, QAimAngles);

		if (flPSilent > 0 && flPSilent <= 1 && CanAttack())
		{
			QAngle QAnglePerfectSilent = QAimAngles;

			QAnglePerfectSilent += g_Local.vPunchangle;

			QAnglePerfectSilent.Normalize();

			g_NoSpread.GetSpreadOffset(g_Local.weapon.random_seed, 1, QAnglePerfectSilent, QAnglePerfectSilent);

			Vector vecPsilentFOV;
			QAnglePerfectSilent.AngleVectors(&vecPsilentFOV, NULL, NULL);
			vecPsilentFOV.Normalize();

			float fov = vecPsilentFOV.AngleBetween(g_PlayerExtraInfoList[iTarget].vHitbox[iHitbox] - g_Local.vEye);

			if (fov <= flPSilent)
			{
				cmd->buttons |= IN_ATTACK;

				g_Utils.MakeAngle(false, QAnglePerfectSilent, cmd);
				g_Utils.bSendpacket(false);

				dwBlockAttack = GetTickCount();
				return;
			}
		}

		QNewAngles[0] = QAimAngles[0] - g_Local.vPunchangle[0] * flRecoilCompensationPitch;
		QNewAngles[1] = QAimAngles[1] - g_Local.vPunchangle[1] * flRecoilCompensationYaw;
		QNewAngles[2] = 0;

		QNewAngles.Normalize();

		/*if (cmd->buttons & IN_ATTACK && CanAttack())
			g_NoSpread.GetSpreadOffset(g_Local.weapon.random_seed, 1, QNewAngles, QNewAngles);*/

		if (flSpeedScaleFov > 0 && flSpeedScaleFov <= 100 && g_Local.vPunchangle.IsZero() && !std::isnan(g_PlayerExtraInfoList[iTarget].fHitboxFOV[iHitbox]))
			flSpeed = flSpeed - (((g_PlayerExtraInfoList[iTarget].fHitboxFOV[iHitbox] * (flSpeed / m_flCurrentFOV)) * flSpeedScaleFov) / 100);//speed - (((fov * (speed / 180)) * scale) / 100)

		SmoothAimAngles(QMyAngles, QNewAngles, QSmoothAngles, flSpeed, bSpeedSpiral, flSpeedSpiralX, flSpeedSpiralY);

		if (flAccuracy > 0)
		{
			bBlock = true;

			QAngle QAngleAccuracy = QAimAngles;

			Vector vecSpreadDir;

			if (flAccuracy == 1)//Aiming
			{
				QSmoothAngles.AngleVectors(&vecSpreadDir, NULL, NULL);

				vecSpreadDir.Normalize();
			}
			else if (flAccuracy == 2) //Recoil
			{
				Vector vecRandom, vecForward;

				SmoothAimAngles(QMyAngles, QAimAngles, QAngleAccuracy, flSpeed, bSpeedSpiral, flSpeedSpiralX, flSpeedSpiralY);

				QAngleAccuracy[0] += g_Local.vPunchangle[0];
				QAngleAccuracy[1] += g_Local.vPunchangle[1];
				QAngleAccuracy[2] = NULL;

				QAngleAccuracy.Normalize();

				QAngleAccuracy.AngleVectors(&vecForward, NULL, NULL);

				vecSpreadDir = vecForward;

				vecSpreadDir.Normalize();
			}
			else //Recoil / Spread
			{
				Vector vecRandom, vecRight, vecUp, vecForward;

				SmoothAimAngles(QMyAngles, QAimAngles, QAngleAccuracy, flSpeed, bSpeedSpiral, flSpeedSpiralX, flSpeedSpiralY);

				QAngleAccuracy[0] += g_Local.vPunchangle[0];
				QAngleAccuracy[1] += g_Local.vPunchangle[1];
				QAngleAccuracy[2] = NULL;

				QAngleAccuracy.Normalize();

				QAngleAccuracy.AngleVectors(&vecForward, &vecRight, &vecRight);

				g_NoSpread.GetSpreadXY(g_Local.weapon.random_seed, 1, vecRandom);

				vecSpreadDir = vecForward + (vecRight * vecRandom[0]) + (vecUp * vecRandom[1]);

				vecSpreadDir.Normalize();
			}

			for (unsigned int x = 0; x < Hitboxes.size(); x++)
			{
				unsigned int hitbox = Hitboxes[x];

				if (g_Utils.IsBoxIntersectingRay(g_PlayerExtraInfoList[iTarget].vHitboxMin[hitbox], g_PlayerExtraInfoList[iTarget].vHitboxMax[hitbox], g_Local.vEye, vecSpreadDir))
				{
					bBlock = false;
					break;
				}
			}
		}

		if (cmd->buttons & IN_ATTACK)
			bAttack = true;
		else if (config.legit[iWeaponID].aim_speed > 0)//Auto aim
		{
			bAttack = true;
			bBlock = true;
		}

		if (bAttack)
		{
			QSmoothAngles.Normalize();

			if (ShouldWriteAimAngles(QSmoothAngles, cmd))
			{
				g_Utils.MakeAngle(false, QSmoothAngles, cmd);

				g_Engine.SetViewAngles(QSmoothAngles);
			}

			if (!bBlock)
				cmd->buttons |= IN_ATTACK;
			else if (cmd->buttons & IN_ATTACK)
				cmd->buttons &= ~IN_ATTACK;

			if (!g_Local.vPunchangle.IsZero2D())
				dwBlockAttack = GetTickCount();
		}
	}
	else if (flBlockAttackAfterKill > 0 && GetTickCount() - dwBlockAttack < flBlockAttackAfterKill)
	{
		cmd->buttons &= ~IN_ATTACK;
	}
}
