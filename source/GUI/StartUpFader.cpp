/****************************************************************************
 * StartUpFader
 ***************************************************************************/
#include "StartUpFader.hpp"

#define FADE_STEP	40

StartUpFader::StartUpFader(Screen *s)
	: screen(s), Thread(LWP_THREAD_NULL), Lock(LWP_MUTEX_NULL), WakeCond(LWP_COND_NULL), IdleCond(LWP_COND_NULL),
	  isPending(false), pendingFade(false), showCancel(false), redraw(false), isIdle(true), exitRequested(false)
{
	LWP_MutexInit(&Lock, false);
	LWP_CondInit(&WakeCond);
	LWP_CondInit(&IdleCond);
}

StartUpFader::~StartUpFader()
{
	Stop();
	LWP_CondDestroy(IdleCond);
	LWP_CondDestroy(WakeCond);
	LWP_MutexDestroy(Lock);
}

void StartUpFader::Start()
{
	if (Thread != LWP_THREAD_NULL)
		return;

	exitRequested = false;
	if (LWP_CreateThread(&Thread, ThreadCallback, this, NULL, 65536, 70) < 0)
		Thread = LWP_THREAD_NULL;
}

void StartUpFader::Stop()
{
	if (Thread == LWP_THREAD_NULL)
		return;

	LWP_MutexLock(Lock);
	exitRequested = true;
	LWP_CondSignal(WakeCond);
	LWP_MutexUnlock(Lock);

	LWP_JoinThread(Thread, NULL);
	Thread = LWP_THREAD_NULL;
}

void StartUpFader::Post(const char *text, bool fade)
{
	if (!text)
		return;

	//! Draw it directly without a thread
	if (Thread == LWP_THREAD_NULL)
	{
		screen->SetMessage(text);
		screen->DrawFrame(255, showCancel);
		return;
	}

	LWP_MutexLock(Lock);
	//! A message that isn't visible yet still needs its fade
	pendingFade = fade || (isPending && pendingFade);
	pendingText = text;
	isPending = true;
	isIdle = false;
	LWP_CondSignal(WakeCond);
	LWP_MutexUnlock(Lock);
}

void StartUpFader::Fade(const char *text)
{
	Post(text, true);
}

void StartUpFader::Replace(const char *text)
{
	Post(text, false);
}

void StartUpFader::ShowCancel(bool show)
{
	LWP_MutexLock(Lock);
	if (showCancel != show)
	{
		showCancel = show;
		if (Thread != LWP_THREAD_NULL)
		{
			redraw = true;
			isIdle = false;
			LWP_CondSignal(WakeCond);
		}
	}
	LWP_MutexUnlock(Lock);
}

void StartUpFader::WaitIdle()
{
	if (Thread == LWP_THREAD_NULL)
		return;

	LWP_MutexLock(Lock);
	while (!isIdle)
		LWP_CondWait(IdleCond, Lock);
	LWP_MutexUnlock(Lock);
}

void *StartUpFader::ThreadCallback(void *arg)
{
	((StartUpFader *)arg)->ThreadLoop();
	return NULL;
}

void StartUpFader::ThreadLoop()
{
	int alpha = 255;

	LWP_MutexLock(Lock);
	while (true)
	{
		if (!isPending && !redraw && alpha == 255)
		{
			isIdle = true;
			LWP_CondBroadcast(IdleCond);

			if (exitRequested)
				break;

			LWP_CondWait(WakeCond, Lock);
			continue;
		}

		redraw = false;

		std::string text;
		bool newText = false;

		if (isPending && pendingFade && alpha > 0)
		{
			//! Fade out the old message first
			alpha = (alpha > FADE_STEP) ? alpha - FADE_STEP : 0;
		}
		else
		{
			//! Always use the latest message, older ones are skipped if the loader is faster than the fade
			if (isPending)
			{
				text.swap(pendingText);
				newText = true;
				isPending = false;
				pendingFade = false;
			}
			alpha = (alpha < 255 - FADE_STEP) ? alpha + FADE_STEP : 255;
		}

		bool cancel = showCancel;

		//! Never block the loader while drawing
		LWP_MutexUnlock(Lock);
		if (newText)
			screen->SetMessage(text.c_str());
		screen->DrawFrame(alpha, cancel);
		LWP_MutexLock(Lock);
	}
	LWP_MutexUnlock(Lock);
}
