/*
	DeepGlowClone_PiPL.r

	PiPL (Plug-in Property List) resource. After Effects reads this at
	load time to discover the plugin's name, category, entry point, and
	supported pixel formats/flags, without having to load and execute
	the plugin binary first.
*/

#include "AEConfig.h"
#include "AE_EffectVers.h"

#ifndef AE_OS_WIN
	#include "AE_General.r"
#endif

resource 'PiPL' (16000) {
	{
		Kind {
			AEEffect
		},
		Name {
			"DeepGlowClone"
		},
		Category {
			"Stylize"
		},

#ifdef AE_OS_WIN
	#ifdef AE_PROC_INTELx64
		CodeWin64X86 {"EffectMain"},
	#endif
#else
		CodeMacIntel64 {"EffectMain"},
		CodeMacARM64 {"EffectMain"},
#endif
		AE_PiPL_Version {
			2,
			0
		},
		AE_Effect_Spec_Version {
			PF_PLUG_IN_VERSION,
			PF_PLUG_IN_SUBVERS
		},
		AE_Effect_Version {
			524289 /* 1.0 */
		},
		AE_Effect_Info_Flags {
			0
		},
		AE_Effect_Global_OutFlags {
			0x02000000 /* PF_OutFlag_DEEP_COLOR_AWARE */
		},
		AE_Effect_Global_OutFlags_2 {
			0x08000008 /* PF_OutFlag2_FLOAT_COLOR_AWARE | PF_OutFlag2_SUPPORTS_SMART_RENDER */
		},
		AE_Effect_Match_Name {
			"ADBE DeepGlowClone"
		},
		AE_Reserved_Info {
			8
		}
	}
};
