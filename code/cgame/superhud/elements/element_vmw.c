#include "../../cg_local.h"
#include "../superhud_private.h"
#include "../../../qcommon/qcommon.h"

typedef struct
{
	superhudConfig_t config;
	superhudTextContext_t ctx;
	superhudDrawContext_t drawCtx;
} shudElementVMW_t;

void* CG_SHUDElementVMWCreate(const superhudConfig_t* config)
{
	shudElementVMW_t* element;

	SHUD_ELEMENT_INIT(element, config);

	if (config->image.isSet)
	{
		CG_SHUDDrawMakeContext(&element->config, &element->drawCtx);
		element->drawCtx.image = trap_R_RegisterShader(config->image.value);
		if (!element->drawCtx.image)
			CG_Printf("^1VoteMessageWorld image %s is not found\n", config->image.value);
	}
	if (!config->image.isSet || config->text.isSet)
	{
		CG_SHUDTextMakeContext(&element->config, &element->ctx);
		CG_SHUDFillAndFrameForText(&element->config, &element->ctx);
	}

	return element;
}

void CG_SHUDElementVMWRoutine(void* context)
{
	shudElementVMW_t* element = (shudElementVMW_t*)context;
	int time;

	if (cgs.voteTime == 0) return;

	if (cgs.voteModified)
	{
		cgs.voteModified = 0;
		if (!cg_noVoteBeep.integer)
		{
			trap_S_StartLocalSound(cgs.media.talkSound, CHAN_LOCAL_SOUND);
		}
	}

	if (element->config.image.isSet)
	{
		if (element->drawCtx.image)
		{
			CG_SHUDFill(&element->config);
			CG_SHUDDrawStretchPicCtx(&element->config, &element->drawCtx);
			CG_SHUDDrawBorder(&element->config);
		}
		if (!element->config.text.isSet) return;
	}
	if (element->config.text.isSet)
	{
		element->ctx.text = element->config.text.value;
	}
	else if (element->config.style.isSet && element->config.style.value == 2)
	{
		time = (VOTE_TIME - (cg.time - cgs.voteTime) + 999) / 1000;
		if (time < 0) time = 0;
		if (time > VOTE_TIME / 1000) time = VOTE_TIME / 1000;
		element->ctx.text = va(CG_LoadScreenActive() ? "Press ESC to vote (%is)" : "Vote in progress (%is)", time);
	}
	else
	{
		time = (VOTE_TIME - (cg.time - cgs.voteTime)) / 1000;
		if (time < 0) time = 0;
		element->ctx.text = va("VOTE(%i):%s yes(F1):%i no(F2):%i", time, cgs.voteString, cgs.voteYes, cgs.voteNo);
	}

	CG_SHUDTextPrint(&element->config, &element->ctx);
}

void CG_SHUDElementVMWDestroy(void* context)
{
	if (context)
	{
		Z_Free(context);
	}
}
