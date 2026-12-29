/****************************************************************************
 * Copyright (C) 2010
 * by Dimok
 *
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any
 * damages arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any
 * purpose, including commercial applications, and to alter it and
 * redistribute it freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you
 * must not claim that you wrote the original software. If you use
 * this software in a product, an acknowledgment in the product
 * documentation would be appreciated but is not required.
 *
 * 2. Altered source versions must be plainly marked as such, and
 * must not be misrepresented as being the original software.
 *
 * 3. This notice may not be removed or altered from any source
 * distribution.
 ***************************************************************************/
#include "ThreadedTask.hpp"

ThreadedTask * ThreadedTask::instance = NULL;

ThreadedTask::ThreadedTask()
	: ExecuteRequested(false), ExitRequested(false)
{
	LWP_MutexInit(&ListLock, false);
	LWP_CondInit(&ListCond);
	LWP_CreateThread (&Thread, ThreadCallback, this, NULL, 16384, 70);
}

ThreadedTask::~ThreadedTask()
{
	LWP_MutexLock(ListLock);
	ExitRequested = true;
	LWP_CondSignal(ListCond);
	LWP_MutexUnlock(ListLock);
	LWP_JoinThread(Thread, NULL);
	LWP_CondDestroy(ListCond);
	LWP_MutexDestroy(ListLock);
}

void ThreadedTask::Add(const std::pair<cCallback *, Callback> &callback, void *arg)
{
	LWP_MutexLock(ListLock);
	CallbackList.push_back(callback);
	ArgList.push_back(arg);
	LWP_MutexUnlock(ListLock);
}

void ThreadedTask::Execute()
{
	LWP_MutexLock(ListLock);
	ExecuteRequested = true;
	LWP_CondSignal(ListCond);
	LWP_MutexUnlock(ListLock);
}

void * ThreadedTask::ThreadCallback(void *arg)
{
	ThreadedTask * myInstance = (ThreadedTask *) arg;

	LWP_MutexLock(myInstance->ListLock);
	while(!myInstance->ExitRequested)
	{
		while(!myInstance->ExecuteRequested && !myInstance->ExitRequested)
			LWP_CondWait(myInstance->ListCond, myInstance->ListLock);

		myInstance->ExecuteRequested = false;

		while(!myInstance->CallbackList.empty())
		{
			std::pair<cCallback *, Callback> callback = myInstance->CallbackList[0];
			void *callbackArg = myInstance->ArgList[0];
			myInstance->CallbackList.erase(myInstance->CallbackList.begin());
			myInstance->ArgList.erase(myInstance->ArgList.begin());

			//! Don't block other threads while the callback is running
			LWP_MutexUnlock(myInstance->ListLock);

			if(callback.first)
				callback.first->Execute(callbackArg);

			else if(callback.second)
				callback.second(callbackArg);

			LWP_MutexLock(myInstance->ListLock);
		}
	}
	LWP_MutexUnlock(myInstance->ListLock);

	return NULL;
}
