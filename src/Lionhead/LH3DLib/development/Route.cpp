#include <Lionhead/LH3DLib/development/Route.h>
#include <Lionhead/LH3DLib/development/RPHolder.h>

#include <stddef.h> /* For NULL */

void(__cdecl* RPHolder::SearchSquare)(int x, int z, RPHolder* holder) = NULL;
void(__cdecl* RPHolder::AddSpecialObjects)(RPHolder* holder) = NULL;

RPHolder::RPHolder()
{
	Follow = NULL;
	Empty();
}

void RPHolder::InitialiseSystem(void(__cdecl* search_square)(int, int, RPHolder*),
                                void(__cdecl* add_special_objects)(RPHolder*))
{
	SearchSquare = search_square;
	AddSpecialObjects = add_special_objects;
}

void RPHolder::Init(RPFollow* follow)
{
	Follow = follow;
}
