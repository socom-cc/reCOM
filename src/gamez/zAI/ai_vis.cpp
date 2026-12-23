/* How well an AI sees something: SOCOM 2's new class. The unit's name is the user's (function-map.tsv). */
#include "gamez/zAI/zai.h"

#include <math.h>

/* names in this unit: guesses */
struct visrange
{
	f32 m_low;
	f32 m_high;
	f32 m_scale;
};

/* s2_proto 0x5095f0: new; by factor and range class: the scaled factor blends from m_low to m_high (not held to them) */
static const visrange vis_ranges[6][4] =
{
	{ { 5.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 1.0f }, { 0.0f, 1.0f, 1.0f }, { 0.0f, 1.0f, 1.0f } }, /* distance */
	{ { 1.0f, 2.0f, 0.0199999996f /* 0x3ca3d70a */ }, { 0.0f, 5.0f, 0.0199999996f }, { -0.5f, 1.5f, 0.0199999996f }, { -0.5f, 0.5f, 0.0199999996f } }, /* speed */
	{ { 0.5f, 1.0f, 1.0f }, { 0.0f, 1.0f, 1.0f }, { 0.0f, 1.0f, 1.0f }, { 0.0f, 1.0f, 1.0f } }, /* seen already */
	{ { 0.5f, 1.0f, 1.0f }, { 0.5f, 1.0f, 1.0f }, { -1.0f, 1.0f, 1.0f }, { -1.0f, 1.0f, 1.0f } }, /* concealment */
	{ { 0.5f, 1.0f, 1.0f }, { 0.0f, 1.0f, 1.0f }, { -1.0f, 0.5f, 1.0f }, { -1.0f, 0.5f, 1.0f } }, /* stance */
	{ { -1.5f, 1.0f, 1.0f }, { -1.5f, 1.0f, 1.0f }, { -1.5f, 0.5f, 1.0f }, { -1.5f, 0.0f, 1.0f } } /* line */
};

/* s2_proto 0x509710: new; by range class: the weights of the six factors, then one for the sum. The first six are divided by their sum at the first use */
/* s2_proto 0x509728: new; in that table: the first weight for the sum */
static f32 vis_weights[4][7] =
{
	{ 1.0f, 1.0f, 1.0f, 0.100000002f /* 0x3dcccccd */, 0.0f, 0.5f, 1.0f },
	{ 0.75f, 0.75f, 0.5f, 0.25f, 0.100000002f, 0.5f, 1.0f },
	{ 0.25f, 0.350000001f /* 0x3eb33333 */, 0.25f, 0.25f, 0.100000002f, 0.75f, 1.0f },
	{ 0.25f, 0.25f, 0.25f, 0.25f, 0.100000002f, 0.75f, 1.0f }
};

/* s2_proto 0x509780: new; where the range classes end: a distance, then two values of the distance factor (300 and 700) */
static const f32 vis_near = 100.0f;
/* s2_proto 0x509784: new; the second */
static const f32 vis_middle = 0.700000003f /* 0x3f333333 */;
/* s2_proto 0x509788: new; the third */
static const f32 vis_far = 0.30000002f /* 0x3e99999a */;

/* s2_proto 0x1d8250: new; it runs for every new CAiVisibility; from the second time on the sums are 1 already */
void CAiVisibility::NormalizeWeights()
{
	for (s32 i = 0; i < 4; i++)
	{
		f32 *w = vis_weights[i];
		f32 inv = 1.0f / (w[0] + w[1] + w[2] + w[3] + w[4] + w[5]);

		for (s32 k = 0; k < 6; k++)
			w[k] *= inv;
	}
}

/* s2_proto 0x1d8210: new; the factors are not set here */
CAiVisibility::CAiVisibility(u32 viewer, u32 target)
{
	m_viewer = viewer;
	m_target = target;
	m_range = 2;
	m_set = 0;
	NormalizeWeights();
}

/* s2_proto 0x1d8150: new; 1 at the viewer down to 0 at 1000 (0x557cf8, 0x557cfc (s2)), but up to 100 the factor is distance / 100 */
void CAiVisibility::SetDistance(float distance)
{
	/* s2_proto 0x5590c0: new; kept for nobody */
	static f32 factor;
	factor = 0.00100000005f /* 0x3a83126f */ * (1000.0f - distance);

	if (distance <= vis_near)
	{
		factor = distance / vis_near;
		m_range = 0;
	}
	else if (!(factor < vis_middle))
		m_range = 1;
	else if (!(factor < vis_far))
		m_range = 2;
	else
		m_range = 3;

	m_factor[VIS_DISTANCE] = factor;
	m_set |= 1 << VIS_DISTANCE;
}

/* s2_proto 0x1d7f10: new; the weighted sum of the factors that are set. Two special cases: who hardly moves, does not stand, is well covered and was not seen yet counts a quarter; close by without any cover, he is seen at once */
float CAiVisibility::Compute() const
{
	/* s2_proto 0x509790: new; the seven ones these start from */
	f32 weight[6] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
	f32 scale = 1.0f;

	if (m_factor[VIS_SPEED] <= 0.100000002f /* 0x3dcccccd */ && m_factor[VIS_STANCE] < 1.0f && m_factor[VIS_LINE] <= 0.25f && m_factor[VIS_SEEN] <= 0.5f)
	{
		scale = 0.25f;
		weight[VIS_DISTANCE] = 0.5f;
	}
	else if (!(m_factor[VIS_SEEN] < 1.0f))
	{
		scale = 2.0f * m_factor[VIS_SEEN];
	}

	if (m_range == 0 && m_factor[VIS_LINE] == 1.0f)
		scale = 1000.0f;

	f32 sum = 0.0f;

	for (s32 i = 0; i < 6; i++)
	{
		if (m_set & (1 << i))
		{
			const visrange &range = vis_ranges[i][m_range];
			f32 k = m_factor[i] * range.m_scale;
			f32 v = range.m_high * k + range.m_low * (1.0f - k);
			sum += weight[i] * v * vis_weights[m_range][i];
		}
	}

	sum *= vis_weights[m_range][6];

	if (!(sum <= 0.0f))
		sum *= scale;

	return sum;
}
