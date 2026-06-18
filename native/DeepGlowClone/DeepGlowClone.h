/*
	DeepGlowClone.h

	Parameter and string definitions for the DeepGlowClone After Effects
	plugin. Built against Adobe's After Effects Effects SDK
	(AE_Effect.h / AE_EffectCB.h / Param_Utils.h).
*/

#pragma once

#ifndef DEEPGLOWCLONE_H
#define DEEPGLOWCLONE_H

#include "AEConfig.h"
#include "AE_Effect.h"
#include "AE_EffectCB.h"
#include "AE_Macros.h"
#include "Param_Utils.h"
#include "AE_EffectCBSuites.h"
#include "String_Utils.h"
#include "AE_GeneralPlug.h"
#include "AEFX_ChannelDepthTpl.h"
#include "AEGP_SuiteHandler.h"

#include "DeepGlowClone_Strings.h"

#define DEEPGLOW_MAJOR_VERSION 1
#define DEEPGLOW_MINOR_VERSION 0
#define DEEPGLOW_BUG_VERSION 0
#define DEEPGLOW_STAGE_VERSION PF_Stage_DEVELOP
#define DEEPGLOW_BUILD_VERSION 1

enum {
	DEEPGLOW_INPUT = 0,
	DEEPGLOW_THRESHOLD,
	DEEPGLOW_INTENSITY,
	DEEPGLOW_RADIUS,
	DEEPGLOW_PASSES,
	DEEPGLOW_COLOR,
	DEEPGLOW_COMPOSITE_MODE,
	DEEPGLOW_NUM_PARAMS
};

enum {
	COMPOSITE_DISK_ID = 1,
	THRESHOLD_DISK_ID,
	INTENSITY_DISK_ID,
	RADIUS_DISK_ID,
	PASSES_DISK_ID,
	COLOR_DISK_ID,
	COMPOSITE_MODE_DISK_ID
};

#define THRESHOLD_MIN 0.0
#define THRESHOLD_MAX 255.0
#define THRESHOLD_DFLT 180.0

#define INTENSITY_MIN 0.0
#define INTENSITY_MAX 500.0
#define INTENSITY_DFLT 150.0

#define RADIUS_MIN 1.0
#define RADIUS_MAX 200.0
#define RADIUS_DFLT 40.0

#define PASSES_MIN 1
#define PASSES_MAX 6
#define PASSES_DFLT 4

enum {
	COMPOSITE_ORIGINAL_PLUS_GLOW = 1,
	COMPOSITE_GLOW_ONLY
};

typedef struct DeepGlowParams {
	PF_FpLong		threshold;
	PF_FpLong		intensity;
	PF_FpLong		radius;
	A_long			passes;
	PF_Pixel		tintColor;
	A_long			compositeMode;
} DeepGlowParams;

extern "C" {

DllExport PF_Err
EffectMain(
	PF_Cmd			cmd,
	PF_InData		*in_data,
	PF_OutData		*out_data,
	PF_ParamDef		*params[],
	PF_LayerDef		*output,
	void			*extra);

}

#endif // DEEPGLOWCLONE_H
