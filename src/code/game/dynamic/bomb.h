// bomb.h -- a setting of a bomb

#ifndef BOMB_H
#define BOMB_H


/*
================
Bomb_SetNapalmInfo

How far the fire of a napalm bomb grows
================
*/
static inline void Bomb_SetNapalmInfo(BombStruct *pBomb, u16 napalmMaxSize)
{
    pBomb->napalmMaxSize = napalmMaxSize;
}

#endif
