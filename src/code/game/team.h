// team.h -- teams and alliances by their numbers

#ifndef TEAM_H
#define TEAM_H


/*
================
Team_GetTeam

The team with number i, or NULL behind the last one. 127 stands for no team, and something was done for other
wrong numbers: the test is still there.
================
*/
static inline TeamStruct *Team_GetTeam(int i)
{
    if (i >= 5) {
        if (i != 127) {
            // nothing under this test in the release
        }

        return NULL;
    } else {
        return &gTeams[i];
    }
}

/*
================
Team_GetAlliance

The alliance with number i
================
*/
static inline AllianceStruct *Team_GetAlliance(int i)
{
    return &gAlliances[i];
}

/*
================
Team_AddTargetKill

Counts a target for the alliance of a team. Nothing happens for a wrong number or for a team without an
alliance. BUG: 5 is let through, but the last team is 4
================
*/
static inline void Team_AddTargetKill(int teamNum)
{
    if (teamNum < 0 || teamNum >= 6 || !gTeams[teamNum].pAlliance) {
        return;
    }

    gTeams[teamNum].pAlliance->targetKills++;
}

#endif
