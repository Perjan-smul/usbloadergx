/****************************************************************************
 * StartUpFader
 *
 * Draws the messages of the startup screen in a thread, so that
 * the loader doesn't have to wait until a message is faded.
 *
 * Only this thread is allowed to draw between Start() and Stop().
 ***************************************************************************/
#ifndef _STARTUPFADER_HPP_
#define _STARTUPFADER_HPP_

#include <string>
#include <gctypes.h>
#include <ogc/lwp.h>
#include <ogc/mutex.h>
#include <ogc/cond.h>

class StartUpFader
{
public:
	//! Both functions are only called by the drawing thread
	class Screen
	{
	public:
		virtual ~Screen() {}
		virtual void SetMessage(const char *text) = 0;
		//! Has to wait for the vertical sync
		virtual void DrawFrame(int messageAlpha, bool showCancel) = 0;
	};

	StartUpFader(Screen *screen);
	~StartUpFader();
	void Start();
	//! Finishes the current fade and ends the thread
	void Stop();
	//! Fade to a new message, returns immediately
	void Fade(const char *text);
	//! Replace the message without fading out, used for countdowns
	void Replace(const char *text);
	void ShowCancel(bool show);
	//! Wait until the last message is fully visible and nothing is drawn anymore
	void WaitIdle();

private:
	static void *ThreadCallback(void *arg);
	void ThreadLoop();
	void Post(const char *text, bool fade);

	Screen *screen;
	lwp_t Thread;
	mutex_t Lock;
	cond_t WakeCond;
	cond_t IdleCond;
	std::string pendingText;
	bool isPending;
	bool pendingFade;
	bool showCancel;
	bool redraw;
	bool isIdle;
	bool exitRequested;
};

#endif
