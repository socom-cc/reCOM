/* zui_skb_korean.cpp - new in SOCOM 2 (guess: the file's name, settled by the user): Korean input for
 * the on-screen and the USB keyboard. The letters (jamo) typed are put together to one syllable, or
 * split in two, by rules that UiParams.rdr's KoreanInputRules gives: a production is a named choice of
 * letter sequences, each with a value; a complete character is a row of productions, and its code is
 * the sum of their values. The prototype's data has no KoreanInputRules (nor a key that is a jamo), so
 * no letter ever makes a character with it. */
#include "gamez/zUI/zui_skb.h"
#include "gamez/zReader/zrdr.h"
#include <new>
#include <string.h>
#include <vector>

/* a part of a production: letters and what they add to the character (20 bytes) */
struct KorSequence
{
	std::vector<u8> m_jamo;  /* +0x0 Seq */
	CInit<int, 0> m_val;     /* +0xc Val */
	CInit<int, 0> m_val2;    /* +0x10 Val2: in the patterns that ask for it */
};

/* 24 bytes */
struct KorProduction
{
	CSaferStr m_name;                     /* +0x0 Name */
	std::vector<KorSequence> m_sequences; /* +0xc Sequences */
};

/* a row of CompleteCharacter (16 bytes) */
struct KorCompleteRow
{
	std::vector<u32> m_productions;  /* +0x0 Seq: indices into the productions */
	CInit<bool, false> m_uses_val2;  /* +0xc Val2 given */
};
typedef std::vector<KorCompleteRow> KorCompleteTable;

/* total split in n parts of at least 1, one split after the other (16 bytes) */
class KorPartition
{
public:
	/* s2_proto 0x413a70: new; KorPartition::KorPartition */
	KorPartition(int total, int count)
	{
		/* 1, 1, .. and the rest; no part when it cannot be split so */
		m_total = total;

		if (count <= total && count > 0)
		{
			m_parts.resize(count);

			for (int i = 0; i < count - 1; i++)
				m_parts[i] = 1;

			m_parts.back() = total - count + 1;
		}
	}
	/* s2_proto 0x412190: new; KorPartition::~KorPartition (the vector's) */
	/* s2_proto 0x4138e0: new; KorPartition::IsValid */
	bool IsValid() const { return m_parts.size() != 0; }
	/* s2_proto 0x413940: new; KorPartition::GetPartLength */
	int GetPartLength(int i) const { return (int)m_parts[i]; }
	int GetPartStart(int i) const;
	void Next();

	CInit<int, 0> m_total;    /* +0x0 */
	std::vector<u32> m_parts; /* +0x4 */
};

/* up to N elements in place, built and destroyed as the count changes */
template <class T, int N>
class SkbFixedVector
{
public:
	/* s2_proto 0x412e30: new; SkbFixedVector<std::vector<u8>,1>::size */
	int size() const { return m_count; }
	/* s2_proto 0x412e10: new; GetPendingBuffer: the i-th element */
	T* Get(int i) { return reinterpret_cast<T*>(m_storage) + i; }
	/* in place in ClearPending, RemoveLastJamo and SetPendingFromComposed; guess: the name */
	void Resize(int count)
	{
		if (count < size())
		{
			for (int i = count; i < size(); i++)
				Get(i)->~T();
		}
		else
		{
			for (int i = size(); i < count; i++)
				new (Get(i)) T;
		}

		/* s2_proto 0x412d60: new; CInit<int,0>::operator= */
		m_count = count;
	}

private:
	CInit<int, 0> m_count;                             /* +0x0 */
	void* m_storage[N * ((sizeof(T) + sizeof(void*) - 1) / sizeof(void*))]; /* +0x4 */
};

/* 0x5dfb80: guess, as the next two: the names */
static KorCompleteTable g_complete_characters; /* CompleteCharacter */
static std::vector<KorProduction*> g_productions; /* 0x5dfba0: Productions */
static SkbFixedVector<std::vector<u8>, 1> g_pending; /* 0x5dfbb0: the letters of the syllable at the insertion point, none when it is finished */

static bool Compose(KorPatternStack &stack, const std::vector<u8> &jamos);
static bool ComposeRange(KorPatternStack &stack, const std::vector<u8> &jamos, int start, int end);
static void LoadCompleteCharacter(KorCompleteTable &table, _zrdr *rules, const char *tag);
static void SetPendingFromComposed(const KorPatternStack &stack);

/* s2_proto 0x411ea0: new; KorPartition::Next: to the next split: first the parts after the first go on by themselves; when they are through, the first part grows by one and they start again */
void KorPartition::Next()
{
	int count = (int)m_parts.size();

	if (count < 2)
	{
		m_parts.resize(0);
		return;
	}

	KorPartition rest(m_total - (int)m_parts[0], 0);
	rest.m_parts.resize(count - 1);

	for (u32 i = 0; i < rest.m_parts.size(); i++)
		rest.m_parts[i] = m_parts[i + 1];

	rest.Next();

	if (rest.IsValid())
	{
		for (u32 i = 0; i < rest.m_parts.size(); i++)
			m_parts[i + 1] = rest.m_parts[i];
	}
	else if (m_total - count < (int)m_parts[0])
	{
		m_parts.resize(0);
	}
	else
	{
		m_parts[0]++;

		for (int i = 1; i < count - 1; i++)
			m_parts[i] = 1;

		m_parts.back() = m_total - (int)m_parts[0] - (count - 2);
	}
}

/* s2_proto 0x412220: new; KorPatternStack::Push (the stack's own function): an empty pattern on top */
static void Push(KorPatternStack &stack)
{
	stack.resize(stack.size() + 1);
}

/* s2_proto 0x412230: new; KorPatternStack::Pop */
static void Pop(KorPatternStack &stack)
{
	stack.pop_back();
}

/* s2_proto 0x4122f0: new; GetPrevComposedChar: the first of two syllables, 0 when there is one */
u16 GetPrevComposedChar(const KorPatternStack &stack)
{
	return (int)stack.size() > 1 ? (u16)stack[stack.size() - 2].m_char : 0;
}

/* s2_proto 0x412320: new; GetLastComposedChar: the stack must not be empty */
u16 GetLastComposedChar(const KorPatternStack &stack)
{
	return stack[stack.size() - 1].m_char;
}

/* s2_proto 0x412360: new; GetLastComposedJamo: the i-th letter of the last syllable */
static u8 GetLastComposedJamo(const KorPatternStack &stack, int i)
{
	return stack[stack.size() - 1].m_jamo[i];
}

/* s2_proto 0x4123a0: new; KorPatternStack::Append: the last syllable gets a sequence's letters and its value */
static void Append(KorPatternStack &stack, const KorSequence &sequence, bool uses_val2)
{
	for (int i = 0; i < (int)sequence.m_jamo.size(); i++)
		stack.back().m_jamo.push_back(sequence.m_jamo[i]);

	stack.back().m_char = (u16)(stack.back().m_char + (u16)(uses_val2 ? sequence.m_val2 : sequence.m_val));
}

/* s2_proto 0x4124a0: new; GetProductionSeq */
static const KorSequence &GetProductionSeq(const KorProduction &production, int i)
{
	return production.m_sequences[i];
}

/* s2_proto 0x412530: new; ComposeJamo: the pending letters and one more. The result: whether they make a syllable (or two), and whether it is one more than before; then the last syllable's letters are the pending ones */
KorComposeResult ComposeJamo(KorPatternStack &stack, u8 jamo)
{
	std::vector<u8> jamos;

	if (g_pending.size() > 0)
	{
		for (int i = 0; i < (int)g_pending.Get(0)->size(); i++)
			jamos.push_back((*g_pending.Get(0))[i]);
	}

	jamos.push_back(jamo);
	KorComposeResult result;

	if (!Compose(stack, jamos))
	{
		result.m_ok = false;
		result.m_grown = false;
		return result;
	}

	bool grown = g_pending.size() < (int)stack.size();
	SetPendingFromComposed(stack);
	result.m_ok = true;
	result.m_grown = grown;
	return result;
}

/* s2_proto 0x4126a0: new; JamoFromName: a letter's number, KOR_JAMO_NONE for another name or none */
/* s2_proto 0x52fd60: new; the letters' names */
u8 JamoFromName(const char *name)
{
	static const char *const c_arrJamoNames[KOR_JAMO_COUNT] =
	{
		"A_Hang", "Ae", "Chieuch", "Cieuc", "E_Hang", "Eo", "Eu", "Hieuh", "I_Hang", "Ieung", "Khieukh",
		"Kiyeok", "Mieum", "Nieun", "O_Hang", "Phieuph", "Pieup", "Rieul", "Sios", "SsangCieuc",
		"SsangKiyeok", "SsangPieup", "SsangSios", "SsangTikeut", "Thieuth", "Tikeut", "U_Hang", "Ya",
		"Yae", "Ye", "Yeo", "Yo", "Yu"
	};

	for (u32 i = 0; i < KOR_JAMO_COUNT; i++)
	{
		if (name != NULL && strcasecmp(name, c_arrJamoNames[i]) == 0)
			return (u8)i;
	}

	return KOR_JAMO_NONE;
}

/* s2_proto 0x412730: new; LoadKoreanInputRules: KoreanInputRules (in the first element of UiParams.rdr's array): Productions, then CompleteCharacter */
void LoadKoreanInputRules(_zrdr *params)
{
	_zrdr* rules = zrdr_flat_findtag_startidx(params->Get(0), "KoreanInputRules", 0);

	for (CRdrNodeItr production(rules, "Productions"); production.IsValid(); production.Next())
	{
		KorProduction* entry = new KorProduction;
		g_productions.push_back(entry);
		entry->m_name = zrdr_find_string_idx(production.Get(), "Name", 1);

		for (CRdrNodeItr sequence(production.Get(), "Sequences"); sequence.IsValid(); sequence.Next())
		{
			entry->m_sequences.resize(entry->m_sequences.size() + 1);
			KorSequence &seq = entry->m_sequences.back();

			for (CRdrNodeItr jamo(sequence.Get(), "Seq"); jamo.IsValid(); jamo.Next())
				seq.m_jamo.push_back(JamoFromName(jamo.GetString()));

			s32 value = 0;
			zrdr_findint(sequence.Get(), "Val", &value, 1);
			seq.m_val = value;
			value = 0;
			zrdr_findint(sequence.Get(), "Val2", &value, 1);
			seq.m_val2 = value;
		}
	}

	LoadCompleteCharacter(g_complete_characters, rules, "CompleteCharacter");
}

/* s2_proto 0x412ba0: new; zrdrNodeCount: an array's elements, 0 for another node or none */
int zrdrNodeCount(_zrdr *node)
{
	return node != NULL ? (int)node->GetArraySize() : 0;
}

/* s2_proto 0x412bd0: new; RemoveLastJamo: Backspace on a syllable that is not finished: its last letter goes. Returns the character that is left, 0 when there is none (nothing was pending, or it was the only letter) */
u16 RemoveLastJamo()
{
	if (g_pending.size() == 0)
		return 0;

	g_pending.Get(0)->pop_back();

	if (g_pending.Get(0)->size() == 0)
	{
		g_pending.Resize(0);
		return 0;
	}

	KorPatternStack stack;
	Compose(stack, *g_pending.Get(0));
#ifdef SOCOM_PORT
	/* s2 quirk: Compose's result is not tested; letters that make no syllable leave the stack empty and
	 * the target reads in front of it (0x412d34) */
	if (stack.size() == 0)
		return 0;
#endif
	return GetLastComposedChar(stack);
}

/* s2_proto 0x412e40: new; ClearPending: the syllable is finished, the next letter starts another */
void ClearPending()
{
	g_pending.Resize(0);
}

/* s2_proto 0x412f40: new; JamoFromLetter: the letter on a key of the Korean PC keyboard; not a letter: the target reads outside the tables (KeyLetter gives a to z and A to Z only) */
/* s2_proto 0x52fb8f: new; the table for a .. z (its start 0x52fbf0 less 'a') */
/* s2_proto 0x52fbcf: new; the table for A .. Z (its start 0x52fc10 less 'A') */
u8 JamoFromLetter(char letter)
{
	static const u8 c_arrLower[26] =
	{
		0x0c, 0x20, 0x02, 0x09, 0x19, 0x11, 0x07, 0x0e, 0x1b, 0x05, 0x00, 0x08, 0x06,
		0x1a, 0x01, 0x04, 0x10, 0x0b, 0x0d, 0x12, 0x1e, 0x0f, 0x03, 0x18, 0x1f, 0x0a
	};
	static const u8 c_arrUpper[26] =
	{
		0x0c, 0x20, 0x02, 0x09, 0x17, 0x11, 0x07, 0x0e, 0x1b, 0x05, 0x00, 0x08, 0x06,
		0x1a, 0x1c, 0x1d, 0x15, 0x14, 0x0d, 0x16, 0x1e, 0x0f, 0x13, 0x18, 0x1f, 0x0a
	};

	if (letter >= 'a' && letter <= 'z')
		return c_arrLower[letter - 'a'];

	return c_arrUpper[letter - 'A'];
}

/* s2_proto 0x412f90: new; SetPendingFromComposed: the last syllable's letters are the pending ones */
static void SetPendingFromComposed(const KorPatternStack &stack)
{
	g_pending.Resize(1);
	g_pending.Get(0)->resize(0);

	for (int i = 0; i < (int)stack[stack.size() - 1].m_jamo.size(); i++)
		g_pending.Get(0)->push_back(GetLastComposedJamo(stack, i));
}

/* s2_proto 0x4138f0: new; GetPatternUsesVal2 */
static bool GetPatternUsesVal2(const KorCompleteTable &table, int i)
{
	return table[i].m_uses_val2;
}

/* s2_proto 0x413a30: new; GetProductionSeqCount */
static int GetProductionSeqCount(const KorProduction &production)
{
	return (int)production.m_sequences.size();
}

/* s2_proto 0x413a50: new; GetPatternProduction */
static u32 GetPatternProduction(const KorCompleteTable &table, int i, int part)
{
	return table[i].m_productions[part];
}

/* s2_proto 0x413c00: new; GetPatternLength */
static int GetPatternLength(const KorCompleteTable &table, int i)
{
	return (int)table[i].m_productions.size();
}

/* s2_proto 0x413910: new; KorProduction::GetChar: a letter of a sequence, in place here */
/* s2_proto 0x413930: new; KorProduction::GetLength: a sequence's letters, in place here */
/* the letters from `start` on are the sequence's; guess: this function (in place twice) and its name */
static bool MatchesSequence(const std::vector<u8> &jamos, int start, const KorSequence &sequence)
{
	for (int i = 0; i < (int)sequence.m_jamo.size(); i++)
	{
		if (jamos[start + i] != sequence.m_jamo[i])
			return false;
	}

	return true;
}

/* s2_proto 0x413160: new; Compose: the letters as one syllable (the first complete character that takes them all, in every split), else as two. On success the syllables are on the stack */
static bool Compose(KorPatternStack &stack, const std::vector<u8> &jamos)
{
	int total = (int)jamos.size();

	for (int i = 0; i < (int)g_complete_characters.size(); i++)
	{
		int length = GetPatternLength(g_complete_characters, i);

		for (KorPartition partition(total, length); partition.IsValid(); partition.Next())
		{
			Push(stack);
			int part;

			for (part = 0; part < length; part++)
			{
				const KorProduction &production = *g_productions[GetPatternProduction(g_complete_characters, i, part)];
				int count = GetProductionSeqCount(production);
				int start = partition.GetPartStart(part);
				int s;

				for (s = 0; s < count; s++)
				{
					const KorSequence &sequence = GetProductionSeq(production, s);

					if (partition.GetPartLength(part) == (int)sequence.m_jamo.size() && MatchesSequence(jamos, start, sequence))
					{
						Append(stack, sequence, GetPatternUsesVal2(g_complete_characters, i));
						break;
					}
				}

				if (s >= count)
					break;
			}

			if (part >= length)
				return true;

			Pop(stack);
		}
	}

	for (KorPartition partition(total, 2); partition.IsValid(); partition.Next())
	{
		int split = partition.GetPartStart(1);

		if (ComposeRange(stack, jamos, 0, split))
		{
			if (ComposeRange(stack, jamos, split, total))
				return true;

			Pop(stack);
		}
	}

	return false;
}

/* s2_proto 0x4134c0: new; ComposeRange: the letters from `start` to before `end` as one syllable, for Compose's split */
static bool ComposeRange(KorPatternStack &stack, const std::vector<u8> &jamos, int start, int end)
{
	int total = end - start;

	for (int i = 0; i < (int)g_complete_characters.size(); i++)
	{
		int length = GetPatternLength(g_complete_characters, i);
		KorPartition partition(total, length);

		while (partition.IsValid())
		{
			Push(stack);
			int part;

			for (part = 0; part < length; part++)
			{
				const KorProduction &production = *g_productions[GetPatternProduction(g_complete_characters, i, part)];
				int count = GetProductionSeqCount(production);
				int first = start;
				int s;

				if (part > 0)
				{
#ifdef SOCOM_PORT
					/* s2 quirk: here the target jumps to the test of the partition (0x4137e8), which is
					 * still valid, and starts over with another pattern on the stack: it never ends,
					 * once the first part of a pattern of several fits. The port looks for the part
					 * where Compose does (guess: what was meant; the target computes no other place,
					 * its comparison has only `start`) */
					first += partition.GetPartStart(part);
#else
					break;
#endif
				}

				for (s = 0; s < count; s++)
				{
					const KorSequence &sequence = GetProductionSeq(production, s);

					if (partition.GetPartLength(part) == (int)sequence.m_jamo.size() && MatchesSequence(jamos, first, sequence))
					{
						Append(stack, sequence, GetPatternUsesVal2(g_complete_characters, i));
						break;
					}
				}

				if (s >= count)
					break;
			}

			if (part >= length)
				return true;

#ifndef SOCOM_PORT
			if (part > 0)
				continue; /* 0x4137e8: no Pop, no Next */
#endif
			Pop(stack);
			partition.Next();
		}
	}

	return false;
}

/* s2_proto 0x413960: new; KorPartition::GetPartStart: where the i-th part starts */
int KorPartition::GetPartStart(int i) const
{
	int start = 0;

	for (int k = 0; k < i; k++)
		start += (int)m_parts[k];

	return start;
}

/* s2_proto 0x413c20: new; LoadCompleteCharacter: each row the productions by their names (an unknown one is left out), Val2 for their second values. A row without either makes no entry, unless a later one does */
static void LoadCompleteCharacter(KorCompleteTable &table, _zrdr *rules, const char *tag)
{
	u32 row = 0;

	for (CRdrNodeItr pattern(rules, tag); pattern.IsValid(); pattern.Next(), row++)
	{
		for (CRdrNodeItr name(pattern.Get(), "Seq"); name.IsValid(); name.Next())
		{
			for (u32 i = 0; i < g_productions.size(); i++)
			{
				const char* string = name.GetString();

				if (string == NULL || strcasecmp(string, g_productions[i]->m_name.c_str()) != 0)
					continue;

				if (table.size() <= row)
					table.resize(row + 1);

				table[row].m_productions.push_back(i);
				break;
			}
		}

		if (zrdr_flat_findtag_startidx(pattern.Get(), "Val2", 0) != NULL)
		{
			if (table.size() <= row)
				table.resize(row + 1);

			table[row].m_uses_val2 = true;
		}
	}
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x412260: new; KorPattern::~KorPattern, made by the compiler */
/* s2_proto 0x4138b0: new; CInit<int, 0>::CInit */
/* s2_proto 0x414250: new; CInit<u16, 0>::CInit */
/* s2_proto 0x54f500: new; the static initialiser: the three objects at the top */
/* s2_proto 0x558afc: new; the 0 that fills the new part of a vector (compiler-made constant) */
/* s2_proto 0x558b00: new; likewise, for KorPartition's */
/* s2_proto 0x558b04: new; the two false of ComposePending's answer (compiler-made constants) */
/* s2_proto 0x558b08: new; likewise, the second */
/* s2_proto 0x558b0c: new; the first false of its other answer (compiler-made constant) */
/* s2_proto 0x5dfb70: new; the registration of g_rows's destructor (compiler-made) */
/* s2_proto 0x5dfb80: new; g_rows */
/* s2_proto 0x5dfb84: new; a part of g_rows (+0x4) */
/* s2_proto 0x5dfb88: new; a part of g_rows (+0x8) */
/* s2_proto 0x5dfb90: new; the registration of g_productions's destructor (compiler-made) */
/* s2_proto 0x5dfba0: new; g_productions */
/* s2_proto 0x5dfba4: new; a part of g_productions (+0x4) */
/* s2_proto 0x5dfba8: new; a part of g_productions (+0x8) */
/* s2_proto 0x5dfbb0: new; g_pending */
/* s2_proto 0x5dfbb4: new; a part of g_pending (+0x4) */
/* s2_proto 0x412240: new; library instance; std::vector<KorPattern>::pop_back */
/* s2_proto 0x412d70: new; library instance; std::vector<u8>::vector */
/* s2_proto 0x412d90: new; library instance; std::vector<u8>::~vector */
/* s2_proto 0x413820: new; library instance; std::reverse_iterator<unsigned*>::operator* */
/* s2_proto 0x413830: new; library instance; std::vector<unsigned>::end */
/* s2_proto 0x413870: new; library instance; std::vector<unsigned>::operator[] */
/* s2_proto 0x413880: new; library instance; std::vector<unsigned>::resize */
/* s2_proto 0x413890: new; library instance; std::vector<unsigned>::vector */
/* s2_proto 0x4138c0: new; library instance; std::vector<u8>::size */
/* s2_proto 0x4138d0: new; library instance; std::vector<KorSequence>::size */
/* s2_proto 0x413920: new; library instance; std::vector<u8>::at */
/* s2_proto 0x413a40: new; library instance; std::vector<unsigned>::at */
/* s2_proto 0x413ed0: new; library instance; std::vector<u8>::insert */
/* s2_proto 0x4140f0: new; library instance; std::vector<u8>::resize */
/* s2_proto 0x414160: new; library instance; std::vector<KorPattern>::resize */
/* s2_proto 0x414230: new; library instance; std::allocator<KorPattern>::allocator */
/* s2_proto 0x414240: new; library instance; std::allocator<KorProduction>::allocator */
/* s2_proto 0x414260: new; library instance; std::vector<KorSequence>::resize */
/* s2_proto 0x414310: new; library instance; std::vector<KorProduction>::resize */
/* s2_proto 0x4143d0: new; library instance; std::vector<KorPattern>::~vector */
/* s2_proto 0x414440: new; library instance; std::vector<KorProduction>::~vector */
/* s2_proto 0x4144b0: new; library instance; std::vector<KorPattern>::clear */
/* s2_proto 0x414520: new; library instance; std::vector<u8>::erase */
/* s2_proto 0x4145a0: new; library instance; std::vector<KorPattern>::erase */
/* s2_proto 0x4146d0: new; library instance; std::vector<KorPattern>::insert */
/* s2_proto 0x414b20: new; library instance; std::vector<KorSequence>::erase */
/* s2_proto 0x414c90: new; library instance; std::vector<KorSequence>::insert */
/* s2_proto 0x4150e0: new; library instance; std::vector<KorProduction>::erase */
/* s2_proto 0x415280: new; library instance; std::vector<KorProduction>::insert */
/* s2_proto 0x415750: new; library instance; std::vector<KorProduction>::clear */
/* s2_proto 0x415820: new; library instance; std::vector<u8>::operator= */
/* s2_proto 0x415870: new; library instance; std::vector<u8>::vector */
/* s2_proto 0x4158c0: new; library instance; std::__vector_deleter<KorSequence,std::allocator<KorSequence>>::~__vector_deleter */
/* s2_proto 0x415930: new; library instance; std::vector<KorSequence>::clear */
/* s2_proto 0x4159f0: new; library instance; std::vector<u8>::init */
/* s2_proto 0x415aa0: new; library instance; std::vector<u8>::do_assign */
/* s2_proto 0x415b80: new; library instance; std::__vector_imp<KorSequence,std::allocator<KorSequence>,0>::~__vector_imp */
/* s2_proto 0x415be0: new; library instance; std::vector<KorProduction*>::~vector */
/* s2_proto 0x415c60: new; library instance; std::vector<KorSequence>::~vector */
/* s2_proto 0x52fdf0: new; the string "KoreanInputRules" */
/* s2_proto 0x52fe08: new; the string "Productions" */
/* s2_proto 0x52fe18: new; the string "Name" */
/* s2_proto 0x52fe20: new; the string "Sequences" */
/* s2_proto 0x52fe30: new; the string "Seq" */
/* s2_proto 0x52fe38: new; the string "Val" */
/* s2_proto 0x52fe40: new; the string "Val2" */
/* s2_proto 0x52fe50: new; the string "CompleteCharacter" */
/* s2_proto 0x52fe70: new; the string "vector::insert length error\n" */
/* s2_proto 0x52fe90: new; the string "Memory allocation failure" */
/* s2_proto 0x52feb0: new; the string "Memory allocation failure" */
/* s2_proto 0x52fed0: new; the string "Memory allocation failure" */
/* s2_proto 0x52fef0: new; the string "Memory allocation failure" */
