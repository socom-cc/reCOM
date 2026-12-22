#ifndef GRAPH_NODE_H
#define GRAPH_NODE_H

/* port: forward declarations for names this header uses */
class CGEdge;
#include <list>
#include "gamez/zSystem/zsys_primitive.h"

class CGNode /* no DWARF definition: layout from the ctor 0x20f780 (36 bytes, CGraph::CreateNode);
 * SOCOM 2 (0x2447a0 (s2), 32 bytes): the name (+0x4) and SetName are gone, the rest moved up */
{
public:
	CGNode();
	virtual ~CGNode(); /* __vt__6CGNode 0x471de0 slot 0 */

	CGEdge* FindEdge(CGNode* node);

	/* s2_proto 0x2455a0: new; CGraph::BuildTree, before the search */
	void Reset(int cost)
	{
		m_prev = NULL;
		m_cost = (f32)cost;
	}

	u32 m_unk_08; /* +0x4 (+0x8 before SOCOM 2): zeroed by the ctor; port: unproven (tree/route use not mapped) */
	const void* m_nodeEx; /* +0x8: the owner's record (CGraph::GetNodeByNodeEx 0x20e8b0; a CAiMap::link or region) */
	std::list<CGEdge*> m_edges; /* +0xc (FindEdge 0x20f550, CreateEdge 0x20ea10) */
	CGNode* m_prev; /* +0x18: zeroed by the ctor; CGraph::BuildTree's shortest-path predecessor (name: port's) */
	f32 m_cost;     /* +0x1c: zeroed by the ctor; BuildTree's path cost, negative while tentative (name: port's) */
};

class CGNodeEx : CGNode {};
#endif