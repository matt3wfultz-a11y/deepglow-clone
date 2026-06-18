/*
	DeepGlowClone_Strings.h

	String table used by DeepGlowClone.cpp for PF_Cmd_GLOBAL_SETUP /
	about-box text and parameter names.
*/

#pragma once

#define STR_NAME				"DeepGlowClone"
#define STR_MATCH_NAME			"ADBE DeepGlowClone"
#define STR_CATEGORY			"Stylize"
#define STR_DESCRIPTION			"Multi-octave bloom/glow effect. Isolates highlights " \
								"above a threshold, blurs them at several increasing " \
								"radii, and adds them back additively over the source."

#define STR_THRESHOLD_PARAM	"Threshold"
#define STR_INTENSITY_PARAM	"Intensity"
#define STR_RADIUS_PARAM		"Radius"
#define STR_PASSES_PARAM		"Passes"
#define STR_COLOR_PARAM			"Glow Color"
#define STR_COMPOSITE_PARAM		"Composite"
#define STR_COMPOSITE_CHOICES	"Original + Glow|Glow Only"
