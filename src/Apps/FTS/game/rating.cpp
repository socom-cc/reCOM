#include "Apps/FTS/game/rating.h"

#include <math.h>

/* SOCOM 2: a new unit; its name and its place are guesses (the user's decision 2026-12-19) */

/* s2_proto 0x4f7350: new; false if he is not of this team */
bool CRatingTeam::GetNewRating(int id, float* rating)
{
	if (rating == NULL)
		return false;

	for (iterator it = begin(); it != end(); ++it)
	{
		if ((*it)->m_id == id)
		{
			*rating = (*it)->m_new_rating;
			return true;
		}
	}

	return false;
}

/* s2_proto 0x4f73d0: new; one step of Elo's rating against the other team's average: what was scored less what was expected, times the
 * factor; nobody falls below 200. The answer is the sum of the changes */
float CRatingTeam::Update(float opponent, float score, bool asTeam, int factor)
{
	float expected = 1.0 / (pow(10.0, (opponent - m_rating) / 400.0f) + 1.0);

	if (asTeam)
	{
		float rating = m_rating + (float)factor * (score - expected);
		m_new_rating = rating < 200.0f ? 200.0f : rating;
		return m_new_rating - m_rating;
	}

	float change = 0.0f;

	for (iterator it = begin(); it != end(); ++it)
	{
		CRatingPlayer* player = *it;
		float rating = player->m_rating + (float)factor * (player->m_share - expected);
		player->m_new_rating = rating < 200.0f ? 200.0f : rating;
		change += player->m_new_rating - player->m_rating;
	}

	return change;
}

/* s2_proto 0x4f7560: new; the team's points among its players by their MVP scores; in the team that won everybody has a half for sure.
 * Without any score nobody gets something. The answer is what was given out */
float CRatingTeam::ShareScore(float score)
{
	float given = 0.0f;

	for (iterator it = begin(); it != end(); ++it)
	{
		CRatingPlayer* player = *it;

		if (m_weights > 0)
		{
			if (m_won)
				player->m_share = (float)player->m_mvp_score * (score - (float)(int)size() * 0.5f) / (float)m_weights + 0.5f;
			else
				player->m_share = score * (float)player->m_mvp_score / (float)m_weights;
		}
		else
		{
			player->m_share = 0.0f;
		}

		given += player->m_share;
	}

	return given;
}

/* s2_proto 0x4f7650: new; 0 for a team without players */
void CRatingTeam::ComputeAverage()
{
	m_rating = 0.0f;

	if (size() == 0)
		return;

	for (iterator it = begin(); it != end(); ++it)
		m_rating += (*it)->m_rating;

	m_rating /= (float)size();
}

/* s2_proto 0x4f7700: new */
void CRatingTeam::SumWeights()
{
	m_weights = 0;

	for (iterator it = begin(); it != end(); ++it)
		m_weights += (*it)->m_mvp_score;
}

/* s2_proto 0x4f7770: new; its players are its own */
CRatingTeam::~CRatingTeam()
{
	for (iterator it = begin(); it != end(); ++it)
		delete *it;

	clear();
}

/* s2_proto 0x4f7880: new; after Compute; the change of a player who came later is the caller's business */
bool CRating::GetNewRating(int id, float* rating)
{
	bool found = false;

	if (rating != NULL)
	{
		for (int i = 0; !found && i < 2; i++)
		{
			if (m_teams[i] != NULL && m_teams[i]->GetNewRating(id, rating))
				found = true;
		}
	}

	return found;
}

/* s2_proto 0x4f7920: new; the points of a game are half a point for each player. The team that lost gets a part of them for each round
 * that it won, by the number of rounds, the winner the rest */
float CRating::Compute()
{
	if (m_teams[0] == NULL || m_teams[1] == NULL)
		return 0.0f;

	int winner = m_teams[1]->m_won ? 1 : 0;
	int loser = (winner + 1) & 1;

	if (!m_as_teams)
	{
		m_teams[0]->SumWeights();
		m_teams[1]->SumWeights();
		m_teams[0]->ComputeAverage();
		m_teams[1]->ComputeAverage();
	}

	int players = m_teams[0]->size() + m_teams[1]->size();
	float points = (float)players * 0.5f;
	float won = 1.0f;
	float lost = 0.0f;

	if (!m_as_teams)
	{
		float rate;

		switch (m_rounds)
		{
		case 3:
			rate = 0.35f /* 0x3eb33333 */;
			break;
		case 5:
			rate = 0.16f /* 0x3e23d70a */;
			break;
		case 7:
			rate = 0.100000002f /* 0x3dcccccd */;
			break;
		case 9:
			rate = 0.070000001f /* 0x3d8f5c29 */;
			break;
		default: /* 11 has a case of its own with the same rate */
			rate = 0.050000001f /* 0x3d4ccccd */;
			break;
		}

		lost = rate * (points * (float)m_teams[loser]->m_rounds_won);
		won = points - lost;
	}

	if (!m_as_teams)
	{
		/* the sum's distance from `points` is taken and thrown away (0x4f7b3c (s2)): a check of the debug build */
		m_teams[winner]->ShareScore(won);
		m_teams[loser]->ShareScore(lost);
	}

	m_factor = m_as_teams ? 50 : players * 3;

	float change = 0.0f;
	change += m_teams[winner]->Update(m_teams[loser]->m_rating, won, m_as_teams, m_factor);
	change += m_teams[loser]->Update(m_teams[winner]->m_rating, lost, m_as_teams, m_factor);
	m_computed = true;
	return change;
}

/* s2_proto 0x4f7c10: new; false if the team is not there */
bool CRating::AddPlayer(float rating, int team, int id, int mvpScore)
{
	CRatingTeam* found = NULL;
	m_computed = false;

	for (int i = 0; i < 2 && found == NULL; i++)
	{
		if (m_teams[i] != NULL && m_teams[i]->m_team == team)
			found = m_teams[i];
	}

	if (found == NULL)
		return false;

	CRatingPlayer* player = new CRatingPlayer(id, team, mvpScore, rating);

	if (player == NULL)
		return false;

	found->push_back(player);
	return true;
}

/* s2_proto 0x4f7d50: new; nothing if there are two already */
void CRating::AddTeam(float rating, int team, int roundsWon, bool won)
{
	CRatingTeam* added = NULL;
	m_computed = false;

	for (int i = 0; i < 2 && added == NULL; i++)
	{
		if (m_teams[i] == NULL)
		{
			m_teams[i] = new CRatingTeam(rating, team, roundsWon, won);
			added = m_teams[i];
		}
	}
}

/* s2_proto 0x4f7e20: new */
CRating::~CRating()
{
	delete m_teams[0];
	delete m_teams[1];
}

/* s2_proto 0x4f7ea0: new; the number of rounds and the factor are not set */
CRating::CRating()
{
	m_teams[0] = NULL;
	m_teams[1] = NULL;
	m_as_teams = false;
	m_computed = false;
}
