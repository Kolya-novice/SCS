#include "Required.h"
#include "Config.h"

extern Config config;

// This pointer to CStudioModelRenderer class !
StudioModelRenderer_d pThis;

//=========================
// StudioDrawModel
//=========================
int StudioDrawModel(int flags)
{
	return oStudioDrawModel(flags);
}

//=========================
// StudioDrawPlayer
//=========================
int StudioDrawPlayer(int flags, struct entity_state_s *pplayer)
{
	return oStudioDrawPlayer(flags, pplayer);
}

//=========================
// StudioGetAnim
// Look up animation data for sequence
//=========================
mstudioanim_t StudioGetAnim(model_t *m_pSubModel, mstudioseqdesc_t *pseqdesc)
{
	return oStudioGetAnim(m_pSubModel, pseqdesc);
}

//=========================
// StudioSetUpTransform
// Interpolate model position and angles and set up matrices
//=========================
void StudioSetUpTransform(int trivial_accept)
{
	oStudioSetUpTransform(trivial_accept);
}

//=========================
// StudioSetupBones
// Set up model bone positions
//=========================
void StudioSetupBones(void)
{
	oStudioSetupBones();
}

//=========================
// StudioCalcAttachments
// Find final attachment points
//=========================
void StudioCalcAttachments(void)
{
	oStudioCalcAttachments();
}

//=========================
// StudioSaveBones
// Save bone matrices and names
//=========================
void StudioSaveBones(void)
{
	oStudioSaveBones();
}

//=========================
// StudioMergeBones
// Merge cached bones with current bones for model
//=========================
void StudioMergeBones(model_t *m_pSubModel)
{
	oStudioMergeBones(m_pSubModel);
}

//=========================
// StudioEstimateInterpolant
// Determine interpolation fraction
//=========================
float StudioEstimateInterpolant(void)
{
	return oStudioEstimateInterpolant();
}

//=========================
// StudioEstimateFrame
// Determine current frame for rendering
//=========================
float StudioEstimateFrame(mstudioseqdesc_t *pseqdesc)
{
	return oStudioEstimateFrame(pseqdesc);
}

//=========================
// StudioFxTransform
// Apply special effects to transform matrix
//=========================
void StudioFxTransform(cl_entity_t *ent, float transform[3][4])
{
	oStudioFxTransform(ent, transform);
}

//=========================
// StudioSlerpBones
// Spherical interpolation of bones
//=========================
void StudioSlerpBones(vec4_t q1[], float pos1[][3], vec4_t q2[], float pos2[][3], float s)
{
	oStudioSlerpBones(q1, pos1, q2, pos2, s);
}

//=========================
// StudioCalcBoneAdj
// Compute bone adjustments ( bone controllers )
//=========================
void StudioCalcBoneAdj(float dadt, float *adj, const byte *pcontroller1, const byte *pcontroller2, byte mouthopen)
{
	oStudioCalcBoneAdj(dadt, adj, pcontroller1, pcontroller2, mouthopen);
}

//=========================
// StudioCalcBoneQuaterion
// Get bone quaternions
//=========================
void StudioCalcBoneQuaterion(int frame, float s, mstudiobone_t *pbone, mstudioanim_t *panim, float *adj, float *q)
{
	oStudioCalcBoneQuaterion(frame, s, pbone, panim, adj, q);
}

//=========================
// StudioCalcBonePosition
// Get bone positions
//=========================
void StudioCalcBonePosition(int frame, float s, mstudiobone_t *pbone, mstudioanim_t *panim, float *adj, float *pos)
{
	oStudioCalcBonePosition(frame, s, pbone, panim, adj, pos);
}

//=========================
// StudioCalcRotations
// Compute rotations
//=========================
void StudioCalcRotations(float pos[][3], vec4_t *q, mstudioseqdesc_t *pseqdesc, mstudioanim_t *panim, float f)
{
	oStudioCalcRotations(pos, q, pseqdesc, panim, f);
}

//=========================
// StudioRenderModel
// Send bones and verts to renderer
//=========================
void StudioRenderModel(void)
{
	cl_entity_s* ent = g_Studio.GetCurrentEntity();

	if (!config.hide_from_obs && config.esp && !g_pGlobals.bSnapshot && !g_pGlobals.bScreenshot)
	{
		if (g_Utils.IsPlayer(ent) && ent->index != g_Local.iIndex)
		{
			if (config.disable_render_teammates && g_Player[ent->index].iTeam == g_Local.iTeam) 
				return;

			if (!config.esp_teammates && g_Player[ent->index].iTeam == g_Local.iTeam)
			{
				oStudioRenderModel();
				g_pGlobals.chams = false;
				return;
			}

			if (config.glow_players)
			{
				glDepthFunc(GL_GREATER);
				glDisable(GL_DEPTH_TEST);
				g_pStudio->SetForceFaceFlags(STUDIO_NF_CHROME);
				ent->curstate.renderfx = kRenderFxGlowShell;
				ent->curstate.renderamt = 12;
				ent->curstate.rendermode = 0;

				if (g_Player[ent->index].iTeam == TERRORIST)
				{
					ent->curstate.rendercolor.r = config.glow_players_t_r;
					ent->curstate.rendercolor.g = config.glow_players_t_g;
					ent->curstate.rendercolor.b = config.glow_players_t_b;
				}
				else if (g_Player[ent->index].iTeam == CT)
				{
					ent->curstate.rendercolor.r = config.glow_players_ct_r;
					ent->curstate.rendercolor.g = config.glow_players_ct_g;
					ent->curstate.rendercolor.b = config.glow_players_ct_b;
				}

				oStudioRenderFinal();
				glEnable(GL_DEPTH_TEST);

				if (!config.chams)
				{
					glDisable(GL_DEPTH_TEST);
					g_pStudio->SetForceFaceFlags(0);
					ent->curstate.renderfx = 0;
					oStudioRenderFinal();
					glEnable(GL_DEPTH_TEST);

					glDepthFunc(GL_LESS);
					oStudioRenderFinal();
				}
			}

			if (config.chams) 
			{
				g_pGlobals.chams = true;

				ent->curstate.rendermode = 0;
				ent->curstate.renderfx = 0;
				ent->curstate.renderamt = 0;
				g_pStudio->SetForceFaceFlags(0);

				if (config.chams_type != 3)
					glDisable(GL_TEXTURE_2D);

				glBindTexture(GL_TEXTURE_2D, 0);

				ent->curstate.rendermode = 0;
				ent->curstate.renderfx = 0;
				ent->curstate.renderamt = 0;
				g_pStudio->SetForceFaceFlags(0);

				if (config.chams_behind_wall) {
					glDepthFunc(GL_GREATER);
					glDisable(GL_DEPTH_TEST);

					if (g_Player[ent->index].iTeam == TERRORIST) {
						g_pGlobals.chams_render_r = config.chams_t_invis_r;
						g_pGlobals.chams_render_g = config.chams_t_invis_g;
						g_pGlobals.chams_render_b = config.chams_t_invis_b;
					}
					else if (g_Player[ent->index].iTeam == CT) {
						g_pGlobals.chams_render_r = config.chams_ct_invis_r;
						g_pGlobals.chams_render_g = config.chams_ct_invis_g;
						g_pGlobals.chams_render_b = config.chams_ct_invis_b;
					}
					else {
						g_pGlobals.chams_render_r = 255;
						g_pGlobals.chams_render_g = 255;
						g_pGlobals.chams_render_b = 255;
					}

					oStudioRenderFinal();
				}

				//g_Engine.Con_Printf("1: %i %i %i\n", g_pGlobals.chams_color.r, g_pGlobals.chams_color.g);

				glEnable(GL_DEPTH_TEST);
				glDepthFunc(GL_LESS);

				if (g_Player[ent->index].iTeam == TERRORIST) {
					g_pGlobals.chams_render_r = config.chams_t_vis_r;
					g_pGlobals.chams_render_g = config.chams_t_vis_g;
					g_pGlobals.chams_render_b = config.chams_t_vis_b;
				}
				else if (g_Player[ent->index].iTeam == CT) {
					g_pGlobals.chams_render_r = config.chams_ct_vis_r;
					g_pGlobals.chams_render_g = config.chams_ct_vis_g;
					g_pGlobals.chams_render_b = config.chams_ct_vis_b;
				}
				else {
					g_pGlobals.chams_render_r = 255;
					g_pGlobals.chams_render_g = 255;
					g_pGlobals.chams_render_b = 255;
				}

				//g_Engine.Con_Printf("2: %i %i %i\n", g_pGlobals.chams_color.r, g_pGlobals.chams_color.g);

				oStudioRenderFinal();

				if (config.chams != 3)
					glEnable(GL_TEXTURE_2D);
			}
			else oStudioRenderModel();
		}
		else oStudioRenderModel();
	}
	else oStudioRenderModel();

	g_pGlobals.chams = false;
}

//=========================
// StudioRenderFinal
// Finalize rendering
//=========================
void StudioRenderFinal(void)
{
	oStudioRenderFinal();
}

//=========================
// StudioRenderFinal_Software
// Software renderer finishing function
//=========================
void StudioRenderFinal_Software(void)
{
	oStudioRenderFinal_Software();
}

//=========================
// StudioRenderFinal_Hardware
// GL&D3D renderer finishing function
//=========================
void StudioRenderFinal_Hardware(void)
{
	oStudioRenderFinal_Hardware();
}

//=========================
// StudioPlayerBlend
// Determine pitch and blending amounts for players
//=========================
void StudioPlayerBlend(mstudioseqdesc_t *pseqdesc, int *pBlend, float *pPitch)
{
	oStudioPlayerBlend(pseqdesc, pBlend, pPitch);
}

//=========================
// StudioEstimateGait
// Estimate gait frame for player
//=========================
void StudioEstimateGait(entity_state_t *pplayer)
{
	oStudioEstimateGait(pplayer);
}

//=========================
// StudioProcessGait
// Process movement of player
//=========================
void StudioProcessGait(entity_state_t *pplayer)
{
	oStudioProcessGait(pplayer);
}

//===================================================================================
// Callgates & Patchgates
//===================================================================================
void __declspec(naked) oStudioRenderModel(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioRenderModel));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioRenderModel;
	}
#endif
}
void __declspec(naked)StudioRenderModel_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioRenderModel));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioRenderModel
	}
#endif
}

int __declspec(naked) oStudioDrawModel(int flags)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioDrawModel));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioDrawModel;
	}
#endif
}
void __declspec(naked) StudioDrawModel_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioDrawModel));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioDrawModel
	}
#endif
}

int __declspec(naked) oStudioDrawPlayer(int flags, struct entity_state_s *pplayer)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioDrawPlayer));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioDrawPlayer;
	}
#endif
}
void __declspec(naked) StudioDrawPlayer_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioDrawPlayer));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioDrawPlayer
	}
#endif
}

mstudioanim_t __declspec(naked) oStudioGetAnim(model_t *m_pSubModel, mstudioseqdesc_t *pseqdesc)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioGetAnim));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioGetAnim;
	}
#endif
}
void __declspec(naked) StudioGetAnim_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioGetAnim));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioGetAnim
	}
#endif
}

void __declspec(naked) oStudioSetUpTransform(int trivial_accept)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioSetUpTransform));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioSetUpTransform;
	}
#endif
}
void __declspec(naked) StudioSetUpTransform_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioSetUpTransform));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioSetUpTransform
	}
#endif
}

void __declspec(naked) oStudioSetupBones(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioSetupBones));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioSetupBones;
	}
#endif
}
void __declspec(naked) StudioSetupBones_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioSetupBones));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioSetupBones
	}
#endif
}

void __declspec(naked) oStudioCalcAttachments(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioCalcAttachments));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioCalcAttachments;
	}
#endif
}
void __declspec(naked) StudioCalcAttachments_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioCalcAttachments));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioCalcAttachments
	}
#endif
}

void __declspec(naked) oStudioSaveBones(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioSaveBones));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioSaveBones;
	}
#endif
}
void __declspec(naked) StudioSaveBones_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioSaveBones));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioSaveBones
	}
#endif
}

void __declspec(naked) oStudioMergeBones(model_t *m_pSubModel)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioMergeBones));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioMergeBones;
	}
#endif
}
void __declspec(naked) StudioMergeBones_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioMergeBones));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioMergeBones
	}
#endif
}

float __declspec(naked) oStudioEstimateInterpolant(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioEstimateInterpolant));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioEstimateInterpolant;
	}
#endif
}
void __declspec(naked) StudioEstimateInterpolant_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioEstimateInterpolant));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioEstimateInterpolant
	}
#endif
}

float __declspec(naked) oStudioEstimateFrame(mstudioseqdesc_t *pseqdesc)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioEstimateFrame));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioEstimateFrame;
	}
#endif
}
void __declspec(naked) StudioEstimateFrame_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioEstimateFrame));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioEstimateFrame
	}
#endif
}

void __declspec(naked) oStudioFxTransform(cl_entity_t *ent, float transform[3][4])
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioFxTransform));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioFxTransform;
	}
#endif
}
void __declspec(naked) StudioFxTransforme_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioFxTransform));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioFxTransform
	}
#endif
}

void __declspec(naked) oStudioSlerpBones(vec4_t q1[], float pos1[][3], vec4_t q2[], float pos2[][3], float s)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioSlerpBones));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioSlerpBones;
	}
#endif
}
void __declspec(naked) StudioSlerpBones_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioSlerpBones));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioSlerpBones
	}
#endif
}

void __declspec(naked) oStudioCalcBoneAdj(float dadt, float *adj, const byte *pcontroller1, const byte *pcontroller2, byte mouthopen)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioCalcBoneAdj));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioCalcBoneAdj;
	}
#endif
}
void __declspec(naked) StudioCalcBoneAdj_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioCalcBoneAdj));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioCalcBoneAdj
	}
#endif
}

void __declspec(naked) oStudioCalcBoneQuaterion(int frame, float s, mstudiobone_t *pbone, mstudioanim_t *panim, float *adj, float *q)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioCalcBoneQuaterion));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioCalcBoneQuaterion;
	}
#endif
}
void __declspec(naked) StudioCalcBoneQuaterion_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioCalcBoneQuaterion));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioCalcBoneQuaterion
	}
#endif
}

void __declspec(naked) oStudioCalcBonePosition(int frame, float s, mstudiobone_t *pbone, mstudioanim_t *panim, float *adj, float *pos)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioCalcBonePosition));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioCalcBonePosition;
	}
#endif
}
void __declspec(naked) StudioCalcBonePosition_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioCalcBonePosition));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioCalcBonePosition
	}
#endif
}

void __declspec(naked) oStudioCalcRotations(float pos[][3], vec4_t *q, mstudioseqdesc_t *pseqdesc, mstudioanim_t *panim, float f)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioCalcRotations));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioCalcRotations;
	}
#endif
}
void __declspec(naked) StudioCalcRotations_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioCalcRotations));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioCalcRotations
	}
#endif
}

void __declspec(naked) oStudioRenderFinal(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioRenderFinal));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioRenderFinal;
	}
#endif
}
void __declspec(naked) StudioRenderFinal_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioRenderFinal));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioRenderFinal
	}
#endif
}

void __declspec(naked) oStudioRenderFinal_Software(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioRenderFinal_Software));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioRenderFinal_Software;
	}
#endif
}
void __declspec(naked) StudioRenderFinal_Software_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioRenderFinal_Software));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioRenderFinal_Software
	}
#endif
}

void __declspec(naked) oStudioRenderFinal_Hardware(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioRenderFinal_Hardware));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioRenderFinal_Hardware;
	}
#endif
}
void __declspec(naked) StudioRenderFinal_Hardware_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioRenderFinal_Hardware));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioRenderFinal_Hardware
	}
#endif
}

void __declspec(naked) oStudioPlayerBlend(mstudioseqdesc_t *pseqdesc, int *pBlend, float *pPitch)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioPlayerBlend));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioPlayerBlend;
	}
#endif
}
void __declspec(naked) StudioPlayerBlend_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioPlayerBlend));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioPlayerBlend
	}
#endif
}

void __declspec(naked) oStudioEstimateGait(entity_state_t *pplayer)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioEstimateGait));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioEstimateGait;
	}
#endif
}
void __declspec(naked) StudioEstimateGait_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioEstimateGait));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioEstimateGait
	}
#endif
}

void __declspec(naked) oStudioProcessGait(entity_state_t *pplayer)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %0, %%ecx\n\tjmp *%1"
                         : : "m"(pThis), "m"(g_StudioModelRenderer.StudioProcessGait));
#else
	_asm
	{
		mov ecx, pThis
		jmp g_StudioModelRenderer.StudioProcessGait;
	}
#endif
}
void __declspec(naked) StudioProcessGait_Gate(void)
{
#if defined(__GNUC__)
    __asm__ __volatile__("movl %%ecx, %0\n\tjmp %c1"
                         : "=m"(pThis) : "i"(&StudioProcessGait));
#else
	_asm
	{
		mov pThis, ecx
		jmp StudioProcessGait
	}
#endif
}