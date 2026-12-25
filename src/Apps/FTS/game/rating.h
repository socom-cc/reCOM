#ifndef APPS_FTS_GAME_RATING_H
#define APPS_FTS_GAME_RATING_H

/* SOCOM 2: new; the players' new rating at the end of a network game (CMPExitState::UnInit through its GetNewRating, 0x4e53c0 (s2)).
 * The classes' and functions' names are the user's (2026-12-19); guess: the members' names, and that there is such a header */

#include <list>

/* 24 bytes */
class CRatingPlayer
{
public:
	CRatingPlayer(int id, int team, int mvpScore, float rating)
	{
		m_id = id;
		m_team = team;
		m_mvp_score = mvpScore;
		m_rating = rating;
	}

	int m_id;           /* +0x0 (s2): the seal's address, for the caller */
	int m_team;         /* +0x4 (s2) */
	int m_mvp_score;    /* +0x8 (s2): his weight in the team */
	float m_rating;     /* +0xc (s2) */
	float m_share;      /* +0x10 (s2): of the game's points (ShareScore) */
	float m_new_rating; /* +0x14 (s2) */
};

/* 36 bytes */
class CRatingTeam : public std::list<CRatingPlayer*>
{
public:
	CRatingTeam(float rating, int team, int roundsWon, bool won)
	{
		m_team = team;
		m_rating = rating;
		m_rounds_won = roundsWon;
		m_won = won;
	}

	~CRatingTeam();
	void SumWeights();
	void ComputeAverage();
	float ShareScore(float score);
	float Update(float opponent, float score, bool asTeam, int factor);
	bool GetNewRating(int id, float* rating);

	int m_team;         /* +0xc (s2): 0 the SEALs, 8 the terrorists */
	float m_rating;     /* +0x10 (s2): the average of its players */
	int m_rounds_won;   /* +0x14 (s2) */
	bool m_won;         /* +0x18 (s2) */
	int m_weights;      /* +0x1c (s2) */
	float m_new_rating; /* +0x20 (s2): only when the teams are rated as such */
};

/* 20 bytes */
class CRating
{
public:
	CRating();
	~CRating();
	void AddTeam(float rating, int team, int roundsWon, bool won);
	bool AddPlayer(float rating, int team, int id, int mvpScore);
	float Compute();
	bool GetNewRating(int id, float* rating);

	CRatingTeam* m_teams[2]; /* +0x0 (s2) */
	bool m_as_teams;         /* +0x8 (s2): a rating for each team, not for the players; nothing in the executable sets it */
	bool m_computed;         /* +0x9 (s2) */
	int m_rounds;            /* +0xc (s2): of the game; the caller writes it */
	int m_factor;            /* +0x10 (s2) */
};

#endif
