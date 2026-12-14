
#include "playerbot/playerbot.h"
#include "Action.h"
#include "Queue.h"

#include "playerbot/PlayerbotAIConfig.h"

#include <algorithm>

using namespace ai;


void Queue::Push(ActionBasket *action)
{
	if (action)
    {
        for (ActionBasket* basket : actions)
        {
            if (action->getAction()->getName() == basket->getAction()->getName())
            {
                if (basket->getRelevance() < action->getRelevance())
                {
                    basket->setRelevance(action->getRelevance());
                    basket->setEvent(action->getEvent());
                }
                if (!action->isSkipPrerequisites())
                    basket->clearSkipPrerequisites();
				ActionNode *actionNode = action->getAction();
				if (actionNode)
				    delete actionNode;
                delete action;
                return;
            }
        }
		actions.push_back(action);
    }
}

ActionNode* Queue::Pop(ActionBasket* action)
{
    if (actions.empty())
        return nullptr;

    size_t selectedIdx = actions.size();
    if (action == nullptr)
    {
        float max = -400;
        for (size_t i = 0; i < actions.size(); ++i)
        {
            if (actions[i]->getRelevance() > max)
            {
                max = actions[i]->getRelevance();
                selectedIdx = i;
            }
        }
    }
    else
    {
        for (size_t i = 0; i < actions.size(); ++i)
        {
            if (actions[i] == action)
            {
                selectedIdx = i;
                break;
            }
        }
    }

    if (selectedIdx < actions.size())
    {
        ActionBasket* selection = actions[selectedIdx];
        ActionNode* node = selection->getAction();
        actions[selectedIdx] = actions.back();
        actions.pop_back();
        delete selection;
        return node;
    }

    return nullptr;
}

ActionBasket* Queue::Peek()
{
    float max = -400;
    ActionBasket* selection = NULL;
    for (ActionBasket* basket : actions)
    {
        if (basket->getRelevance() > max)
        {
            max = basket->getRelevance();
            selection = basket;
        }
    }
    return selection;
}

int Queue::Size()
{
	return static_cast<int>(actions.size());
}

void Queue::RemoveExpired()
{
    if (!sPlayerbotAIConfig.expireActionTime || actions.empty())
        return;

    uint32 const expireSeconds = sPlayerbotAIConfig.expireActionTime / 1000;
    for (size_t i = 0; i < actions.size(); )
    {
        ActionBasket* basket = actions[i];
        if (basket->isExpired(expireSeconds))
        {
            ActionNode* action = basket->getAction();
            if (action)
            {
                sLog.outDebug("Action %s is expired", action->getName().c_str());
                delete action;
            }
            delete basket;
            actions[i] = actions.back();
            actions.pop_back();
        }
        else
        {
            ++i;
        }
    }
}

void Queue::Snapshot(std::vector<PendingAction>& out, size_t limit)
{
    out.clear();
    for (ActionBasket* basket : actions)
    {
        ActionNode* node = basket ? basket->getAction() : nullptr;
        if (!node)
            continue;
        out.push_back(PendingAction{ node->getName(), basket->getRelevance() });
    }
    std::sort(out.begin(), out.end(),
        [](PendingAction const& a, PendingAction const& b) { return a.relevance > b.relevance; });
    if (out.size() > limit)
        out.resize(limit);
}
