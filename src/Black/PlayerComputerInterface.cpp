#include "PlayerComputer.h"

GComputerPlayerQueue::~GComputerPlayerQueue() {}

void GComputerPlayerQueue::ValidateAll(GComputerPlayer& player)
{
	GComputerPlayerQueue* queue = player.Queue.head;
	while (queue != NULL)
	{
		GComputerPlayerQueue* next = queue->next.Get();
		bool                  invalid = false;
		if (queue->Target != NULL && !queue->Target->IsAvailable())
		{
			invalid = true;
		}
		if ((queue->Target2 != NULL && !queue->Target2->IsAvailable()) || invalid)
		{
			queue->Destroy(player);
		}
		queue = next;
	}
}
