#include "../../Required.h"

#include "../../Config.h"
extern Config config;

CMisc g_Misc;

void CMisc::FastZoom(struct usercmd_s *cmd)
{
	if (config.fastzoom && IsCurWeaponSniper() && g_Local.iFOV == DEFAULT_FOV && cmd->buttons & IN_ATTACK)
	{
		cmd->buttons &= ~IN_ATTACK;
		cmd->buttons |= IN_ATTACK2;
	}
}

void CMisc::FakeLag(struct usercmd_s *cmd) 
{
	if (config.fakelag.enabled)
	{
		int m_InAttack = (cmd->buttons & IN_ATTACK);

		bool fakelag = false;

		if (!(m_InAttack && CanAttack()))
			fakelag = true;

		if (config.fakelag.whileShooting && m_InAttack && CanAttack())
			fakelag = true;

		if (config.fakelag.move == 1)//On land
		{
			if (g_Local.flVelocity > 0)
				fakelag = false;
		}
		else if (config.fakelag.move == 2)//On move
		{
			if (g_Local.flVelocity <= 0)
				fakelag = false;
		}
		else if (config.fakelag.move == 3)//In air
		{
			if (g_Local.flHeight <= 0)
				fakelag = false;
		}
		
		if (fakelag) 
		{
			static int choked = 0;
			static int good = 0;

			if (config.fakelag.type == 1)//Dynamic
			{
				if (choked < config.fakelag.limit)
				{
					g_Utils.bSendpacket(false);

					choked++;

					good = 0;
				}
				else {
					float one = config.fakelag.limit / 100;
					float tmp = one * config.fakelag.variance;

					good++;

					if (good > tmp) {
						choked = 0;
					}
				}
			}
			else if (config.fakelag.type == 2)//Maximum
			{
				choked++;

				if (choked > 0)
					g_Utils.bSendpacket(false);

				if (choked > config.fakelag.limit)
					choked = -1;//1 tick valid
			}
			else if (config.fakelag.type == 3)//Flucture
			{
				static bool jitter = false;

				if(jitter)
					g_Utils.bSendpacket(false);

				jitter = !jitter;
			}
			else if (config.fakelag.type == 4)//Break lag compensation
			{
				Vector velocity = pmove->velocity;
				velocity.z = 0;

				float len = velocity.Length() * g_Local.flFrametime;

				if (len < 64.0f && velocity.Length() > 0.05f)
				{
					int need_choke = 64.0f / len;

					if (need_choke > config.fakelag.limit)
						need_choke = config.fakelag.limit;

					//g_Engine.Con_NPrintf(1, "need_choke: %i", need_choke);

					if (choked < need_choke)
					{
						g_Utils.bSendpacket(false);

						choked++;
					}
					else {
						choked = 0;
					}

					//g_Engine.Con_NPrintf(2, "choked: %i", choked);
				}
			}
		}
	}
}


void CMisc::AutoPistol(struct usercmd_s *cmd) 
{
	if (config.autopistol && cmd->buttons & IN_ATTACK && IsCurWeaponPistol() && !g_Local.weapon.m_iInReload)
	{
		static bool bFire = false;

		if (CanAttack() && bFire)
		{
			cmd->buttons |= IN_ATTACK;
			bFire = false;
		}
		else if (!bFire) 
		{
			cmd->buttons &= ~IN_ATTACK;
			bFire = true;
		}
	}
}

void CMisc::AutoReload(struct usercmd_s *cmd)
{
	if (config.autoreload && cmd->buttons & IN_ATTACK && g_Local.weapon.m_iClip < 1 && IsCurWeaponGun()) 
	{
		cmd->buttons &= ~IN_ATTACK;
		cmd->buttons |= IN_RELOAD;
	}
}

void CMisc::ThirdPerson(struct ref_params_s *pparams)
{
	if (g_Local.bAlive && config.thirdperson > 0 && !g_pGlobals.bSnapshot && !g_pGlobals.bScreenshot && !config.hide_from_obs) 
	{
		Vector Offset(0, 0, 0);
		Vector r, u, b;

		VectorMul(pparams->right, 0, r);
		VectorMul(pparams->up, 15, u);
		VectorMul(pparams->forward, -(config.thirdperson), b);

		Offset = Offset + r;
		Offset = Offset + u;
		Offset = Offset + b;

		pparams->vieworg[0] += Offset[0];
		pparams->vieworg[1] += Offset[1];
		pparams->vieworg[2] += Offset[2];
	}
}

void change_name(char *str)
{
	if (strstr(str, "  ") != NULL)
	{
		strcpy(strstr(str, "  "), strstr(str, "  ") + 1);
		return;
	}
	if (str[0] == str[strlen(str) - 1])
	{
		char buf[256];
		char sbuf[2] = "A";
		sbuf[0] = str[0];
		strcpy_s(buf, sbuf);
		strcat_s(buf, str);
		strcpy(str, buf);
		return;
	}
	if (strlen(str)>16)
	{
		str[strlen(str) - 1] = 0;
		return;
	}
	if (strstr(str, ".") != NULL)
	{
		*strstr(str, ".") = ',';
		return;
	}
	if (strstr(str, ",") != NULL)
	{
		*strstr(str, ",") = '.';
		return;
	}
	if (strstr(str, " ") != NULL)
	{
		char buf[256];
		strcpy_s(buf, str);
		strcpy(strstr(buf, " ") + 1, strstr(str, " "));
		strcpy(str, buf);
		return;
	}
	if (strstr(str, "-") != NULL)
	{
		*strstr(str, "-") = '=';
		return;
	}
	if (strstr(str, "=") != NULL)
	{
		*strstr(str, "=") = '-';
		return;
	}
	if (strstr(str, ":") != NULL)
	{
		*strstr(str, ":") = ';';
		return;
	}
	if (str[strlen(str) - 1] == str[strlen(str) - 2])
	{
		str[strlen(str) - 1] = 0;
		return;
	}
	strcat(str, ".");
}

void CMisc::NameStealer()
{
	static DWORD timer = GetTickCount();

	if (config.name_stealer > 0)
	{
		char cNames[MAX_CLIENTS][MAX_PLAYER_NAME_LENGTH];
		unsigned int iCount = 0;

		if (GetTickCount() - timer < config.name_stealer)
			return;

		for (int i = 1; i <= g_Engine.GetMaxClients(); i++)
		{
			if (i == g_Local.iIndex)
				continue;

			if (g_PlayerInfoList[i].name == NULL || g_PlayerInfoList[i].name == "")
				continue;

			if (strlen(g_PlayerInfoList[i].name) <= 1)
				continue;

			strcpy_s(cNames[iCount++], g_PlayerInfoList[i].name);
		}

		if (iCount > 0)
		{
			char cmdstr[256];
			char name[MAX_PLAYER_NAME_LENGTH];
			unsigned int n = rand() % iCount;
			strcpy_s(cmdstr, "name \"");
			strcpy_s(name, cNames[n]);
			change_name(name);
			strcat_s(cmdstr, name);
			strcat_s(cmdstr, "\"");
			g_Engine.pfnClientCmd(cmdstr);
		}

		timer = GetTickCount();
	}
}
