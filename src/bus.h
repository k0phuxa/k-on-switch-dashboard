#pragma once
// Room events: a module reports what happened, the others react without knowing about each other. Handlers: lifeEvent, thingsEvent, boardEvent
// Names: concert_ok concert_bad drum_free strum bass feed glass curtain lights_off board photo music_on music_off video game_back morning night
// girl_grab girl_drop thing_grab thing_drop thing_new(number) unlock
void roomEvent(const char*name,int v=0);
