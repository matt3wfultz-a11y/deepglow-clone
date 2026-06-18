/*
	DeepGlowClone.cpp

	After Effects SDK plugin that reproduces the "Deep Glow" bloom look:
	isolate highlights above a threshold, blur them at several increasing
	radii ("octaves"), and add the blurred octaves back over the source.

	Targets 8-bpc ARGB PF_Pixel buffers via the classic (non-SmartFX)
	render path for clarity. To support 16-bpc/32-bpc, port Render() to
	a Smart PreRender/SmartRender pair using AEFX_ChannelDepthTpl, the
	same way Adobe's sample plugins (e.g. "Convolve") do.

	Build: drop this folder into <AE SDK>/Examples/, add it to the SDK's
	build (Visual Studio .sln on Windows, Xcode project on macOS), and
	build the "DeepGlowClone" target to produce DeepGlowClone.aex.
*/

#include "DeepGlowClone.h"

#include <math.h>
#include <string.h>
#include <stdlib.h>

static PF_Err
About(
	PF_InData		*in_data,
	PF_OutData		*out_data,
	PF_ParamDef		*params[],
	PF_LayerDef		*output)
{
	AEGP_SuiteHandler suites(in_data->pica_basicP);

	suites.ANSICallbacksSuite1()->sprintf(
		out_data->return_msg,
		"%s v%d.%d\r%s",
		STR_NAME,
		DEEPGLOW_MAJOR_VERSION,
		DEEPGLOW_MINOR_VERSION,
		STR_DESCRIPTION);

	return PF_Err_NONE;
}

static PF_Err
GlobalSetup(
	PF_InData		*in_data,
	PF_OutData		*out_data,
	PF_ParamDef		*params[],
	PF_LayerDef		*output)
{
	out_data->my_version = PF_VERSION(
		DEEPGLOW_MAJOR_VERSION,
		DEEPGLOW_MINOR_VERSION,
		DEEPGLOW_BUG_VERSION,
		DEEPGLOW_STAGE_VERSION,
		DEEPGLOW_BUILD_VERSION);

	out_data->out_flags = PF_OutFlag_DEEP_COLOR_AWARE |
						   PF_OutFlag_USE_OUTPUT_EXTENT;

	out_data->out_flags2 = PF_OutFlag2_FLOAT_COLOR_AWARE |
							PF_OutFlag2_SUPPORTS_SMART_RENDER;

	return PF_Err_NONE;
}

static PF_Err
ParamsSetup(
	PF_InData		*in_data,
	PF_OutData		*out_data,
	PF_ParamDef		*params[],
	PF_LayerDef		*output)
{
	PF_Err		err = PF_Err_NONE;
	PF_ParamDef	def;

	AEFX_CLR_STRUCT(def);
	PF_ADD_FLOAT_SLIDERX(
		STR_THRESHOLD_PARAM,
		THRESHOLD_MIN,
		THRESHOLD_MAX,
		THRESHOLD_MIN,
		THRESHOLD_MAX,
		THRESHOLD_DFLT,
		PF_Precision_INTEGER,
		0,
		0,
		THRESHOLD_DISK_ID);

	AEFX_CLR_STRUCT(def);
	PF_ADD_FLOAT_SLIDERX(
		STR_INTENSITY_PARAM,
		INTENSITY_MIN,
		INTENSITY_MAX,
		INTENSITY_MIN,
		200.0,
		INTENSITY_DFLT,
		PF_Precision_INTEGER,
		0,
		0,
		INTENSITY_DISK_ID);

	AEFX_CLR_STRUCT(def);
	PF_ADD_FLOAT_SLIDERX(
		STR_RADIUS_PARAM,
		RADIUS_MIN,
		RADIUS_MAX,
		RADIUS_MIN,
		100.0,
		RADIUS_DFLT,
		PF_Precision_INTEGER,
		0,
		0,
		RADIUS_DISK_ID);

	AEFX_CLR_STRUCT(def);
	PF_ADD_SLIDER(
		STR_PASSES_PARAM,
		PASSES_MIN,
		PASSES_MAX,
		PASSES_MIN,
		PASSES_MAX,
		PASSES_DFLT,
		PASSES_DISK_ID);

	AEFX_CLR_STRUCT(def);
	def.flags = PF_ParamFlag_SUPERVISE;
	PF_ADD_COLOR(
		STR_COLOR_PARAM,
		PF_MAX_CHAN8,
		PF_MAX_CHAN8,
		PF_MAX_CHAN8,
		COLOR_DISK_ID);

	AEFX_CLR_STRUCT(def);
	PF_ADD_POPUP(
		STR_COMPOSITE_PARAM,
		2,
		COMPOSITE_ORIGINAL_PLUS_GLOW,
		STR_COMPOSITE_CHOICES,
		COMPOSITE_MODE_DISK_ID);

	out_data->num_params = DEEPGLOW_NUM_PARAMS;

	return err;
}

/* ---- pixel helpers (8-bpc ARGB) ---- */

static inline A_u_char ClampU8(A_long v) {
	return (A_u_char)(v < 0 ? 0 : (v > 255 ? 255 : v));
}

// Raises the black point so only pixels brighter than `threshold`
// survive, same idea as the "Levels: Input Black" trick used in the
// ScriptUI version of this effect.
static void
ExtractHighlights(
	PF_EffectWorld	*src,
	PF_EffectWorld	*dst,
	PF_FpLong		threshold)
{
	for (A_long y = 0; y < src->height; y++) {
		PF_Pixel *srcRow = (PF_Pixel *)((char *)src->data + y * src->rowbytes);
		PF_Pixel *dstRow = (PF_Pixel *)((char *)dst->data + y * dst->rowbytes);

		for (A_long x = 0; x < src->width; x++) {
			PF_Pixel in = srcRow[x];
			PF_FpLong luma = 0.299 * in.red + 0.587 * in.green + 0.114 * in.blue;
			PF_FpLong scale = (luma > threshold && luma > 0.0)
				? (luma - threshold) / luma
				: 0.0;

			dstRow[x].alpha	= in.alpha;
			dstRow[x].red	= ClampU8((A_long)(in.red   * scale));
			dstRow[x].green	= ClampU8((A_long)(in.green * scale));
			dstRow[x].blue	= ClampU8((A_long)(in.blue  * scale));
		}
	}
}

// Separable box blur, run `iterations` times to approximate a Gaussian
// (the same trick Fast Box Blur uses), operating in place on `world`.
static void
BoxBlur(
	PF_EffectWorld	*world,
	A_long			radius,
	A_long			iterations,
	void			*scratchRow)
{
	if (radius < 1) return;
	A_long w = world->width, h = world->height;
	PF_Pixel *scratch = (PF_Pixel *)scratchRow;

	for (A_long iter = 0; iter < iterations; iter++) {
		// Horizontal pass.
		for (A_long y = 0; y < h; y++) {
			PF_Pixel *row = (PF_Pixel *)((char *)world->data + y * world->rowbytes);
			memcpy(scratch, row, w * sizeof(PF_Pixel));

			for (A_long x = 0; x < w; x++) {
				A_long sumA = 0, sumR = 0, sumG = 0, sumB = 0, count = 0;
				for (A_long k = -radius; k <= radius; k++) {
					A_long sx = x + k;
					if (sx < 0 || sx >= w) continue;
					sumA += scratch[sx].alpha;
					sumR += scratch[sx].red;
					sumG += scratch[sx].green;
					sumB += scratch[sx].blue;
					count++;
				}
				row[x].alpha = (A_u_char)(sumA / count);
				row[x].red   = (A_u_char)(sumR / count);
				row[x].green = (A_u_char)(sumG / count);
				row[x].blue  = (A_u_char)(sumB / count);
			}
		}

		// Vertical pass.
		for (A_long x = 0; x < w; x++) {
			for (A_long y = 0; y < h; y++) {
				PF_Pixel *row = (PF_Pixel *)((char *)world->data + y * world->rowbytes);
				scratch[y] = row[x];
			}
			for (A_long y = 0; y < h; y++) {
				A_long sumA = 0, sumR = 0, sumG = 0, sumB = 0, count = 0;
				for (A_long k = -radius; k <= radius; k++) {
					A_long sy = y + k;
					if (sy < 0 || sy >= h) continue;
					sumA += scratch[sy].alpha;
					sumR += scratch[sy].red;
					sumG += scratch[sy].green;
					sumB += scratch[sy].blue;
					count++;
				}
				PF_Pixel *row = (PF_Pixel *)((char *)world->data + y * world->rowbytes);
				row[x].alpha = (A_u_char)(sumA / count);
				row[x].red   = (A_u_char)(sumR / count);
				row[x].green = (A_u_char)(sumG / count);
				row[x].blue  = (A_u_char)(sumB / count);
			}
		}
	}
}

// Additive blend of `glow` onto `dst`, scaled by opacity (0..1) and
// tinted by `tint` (255,255,255 == no tint shift).
static void
AddBlend(
	PF_EffectWorld	*dst,
	PF_EffectWorld	*glow,
	PF_FpLong		opacity,
	PF_Pixel		tint)
{
	for (A_long y = 0; y < dst->height; y++) {
		PF_Pixel *dstRow  = (PF_Pixel *)((char *)dst->data + y * dst->rowbytes);
		PF_Pixel *glowRow = (PF_Pixel *)((char *)glow->data + y * glow->rowbytes);

		for (A_long x = 0; x < dst->width; x++) {
			PF_Pixel g = glowRow[x];
			A_long r = (A_long)(g.red   * tint.red   / 255.0 * opacity);
			A_long gr= (A_long)(g.green * tint.green / 255.0 * opacity);
			A_long b = (A_long)(g.blue  * tint.blue  / 255.0 * opacity);

			dstRow[x].red   = ClampU8(dstRow[x].red   + r);
			dstRow[x].green = ClampU8(dstRow[x].green + gr);
			dstRow[x].blue  = ClampU8(dstRow[x].blue  + b);
			dstRow[x].alpha = ClampU8(dstRow[x].alpha + (A_long)(g.alpha * opacity));
		}
	}
}

static PF_Err
Render(
	PF_InData		*in_data,
	PF_OutData		*out_data,
	PF_ParamDef		*params[],
	PF_LayerDef		*output)
{
	PF_Err	err = PF_Err_NONE;

	PF_FpLong	threshold	= params[DEEPGLOW_THRESHOLD]->u.fs_d.value;
	PF_FpLong	intensity	= params[DEEPGLOW_INTENSITY]->u.fs_d.value / 100.0;
	PF_FpLong	radius		= params[DEEPGLOW_RADIUS]->u.fs_d.value;
	A_long		passes		= params[DEEPGLOW_PASSES]->u.sd.value;
	PF_Pixel	tint		= params[DEEPGLOW_COLOR]->u.cd.value;
	A_long		compositeMode = params[DEEPGLOW_COMPOSITE_MODE]->u.pd.value;

	PF_EffectWorld *input = &params[DEEPGLOW_INPUT]->u.ld;

	// Start the output as the (optionally hidden) source image.
	ERR(PF_COPY(input, output, NULL, NULL));
	if (compositeMode == COMPOSITE_GLOW_ONLY) {
		// Clear to transparent black; the glow passes below add onto this.
		for (A_long y = 0; !err && y < output->height; y++) {
			PF_Pixel *row = (PF_Pixel *)((char *)output->data + y * output->rowbytes);
			memset(row, 0, output->width * sizeof(PF_Pixel));
		}
	}

	PF_EffectWorld glowWorld;
	AEFX_CLR_STRUCT(glowWorld);

	AEGP_SuiteHandler suites(in_data->pica_basicP);

	ERR(suites.WorldSuite2()->PF_NewWorld(
		in_data->effect_ref,
		input->width,
		input->height,
		FALSE,
		PF_PixelFormat_ARGB32,
		&glowWorld));

	A_long scratchSize = (input->width > input->height ? input->width : input->height);
	void *scratchRow = malloc(scratchSize * sizeof(PF_Pixel));

	if (!err && scratchRow) {
		for (A_long p = 0; p < passes && !err; p++) {
			ERR(PF_COPY(input, &glowWorld, NULL, NULL));
			ExtractHighlights(input, &glowWorld, threshold);

			// Each pass is one "octave": progressively larger blur radius.
			PF_FpLong octaveScale = pow(2.0, p) / pow(2.0, (PF_FpLong)(passes - 1));
			A_long passRadius = (A_long)(radius * octaveScale);
			if (passRadius < 1) passRadius = 1;

			BoxBlur(&glowWorld, passRadius, 3, scratchRow);

			AddBlend(output, &glowWorld, intensity / passes, tint);
		}
	}

	if (scratchRow) free(scratchRow);
	if (glowWorld.data) {
		suites.WorldSuite2()->PF_DisposeWorld(in_data->effect_ref, &glowWorld);
	}

	return err;
}

extern "C" DllExport PF_Err
EffectMain(
	PF_Cmd			cmd,
	PF_InData		*in_data,
	PF_OutData		*out_data,
	PF_ParamDef		*params[],
	PF_LayerDef		*output,
	void			*extra)
{
	PF_Err	err = PF_Err_NONE;

	try {
		switch (cmd) {
			case PF_Cmd_ABOUT:
				err = About(in_data, out_data, params, output);
				break;
			case PF_Cmd_GLOBAL_SETUP:
				err = GlobalSetup(in_data, out_data, params, output);
				break;
			case PF_Cmd_PARAMS_SETUP:
				err = ParamsSetup(in_data, out_data, params, output);
				break;
			case PF_Cmd_RENDER:
				err = Render(in_data, out_data, params, output);
				break;
		}
	} catch (PF_Err &thrown_err) {
		err = thrown_err;
	}

	return err;
}
