#include "Combat/LTTurnQueue.h"

void FLTTurnQueue::Add(int32 Id, int32 Speed)
{
}

void FLTTurnQueue::Remove(int32 Id)
{
}

int32 FLTTurnQueue::PopNext()
{
	return INDEX_NONE;
}

TArray<int32> FLTTurnQueue::Preview(int32 Count) const
{
	return {};
}

int32 FLTTurnQueue::Delay(int32 Speed)
{
	return 0;
}
