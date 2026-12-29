/****************************************************************************
 * USB Loader GX
 *
 * gui_imagea_sync.cpp
 ***************************************************************************/
#include <unistd.h>
#include "gui_image_async.h"

std::vector<GuiImageAsync *> GuiImageAsync::List;
lwp_t GuiImageAsync::Thread = LWP_THREAD_NULL;
mutex_t GuiImageAsync::ListLock = LWP_MUTEX_NULL;
cond_t GuiImageAsync::ListCond = LWP_COND_NULL;
GuiImageAsync * volatile GuiImageAsync::InUse = NULL;
u32 GuiImageAsync::ThreadCount = 0;
bool GuiImageAsync::CloseThread = false;

static inline void * memdup(const void* src, size_t len)
{
	if(!src) return NULL;

	void *dst = malloc(len);
	if (dst) memcpy(dst, src, len);
	return dst;
}

static GuiImageData * StdImageLoaderCallback(void *arg)
{
	return new GuiImageData((char *) arg);
}

GuiImageAsync::GuiImageAsync(const char *Filename, GuiImageData * PreloadImg) :
	GuiImage(PreloadImg), imgData(NULL), callback(StdImageLoaderCallback), arg(strdup(Filename))
{
	ThreadInit();
	ThreadAddImage(this);
}

GuiImageAsync::GuiImageAsync(ImageLoaderCallback Callback, const void * Arg, int ArgLen, GuiImageData * PreloadImg) :
	GuiImage(PreloadImg), imgData(NULL), callback(Callback), arg(memdup(Arg, ArgLen))
{
	ThreadInit();
	ThreadAddImage(this);
}

GuiImageAsync::~GuiImageAsync()
{
	ThreadRemoveImage(this);
	ThreadExit();
	while(InUse == this) usleep(100);
	if (imgData) delete imgData;
	if (arg) free(arg);
}

void GuiImageAsync::ThreadAddImage(GuiImageAsync *Image)
{
	LWP_MutexLock(ListLock);
	List.push_back(Image);
	LWP_CondSignal(ListCond);
	LWP_MutexUnlock(ListLock);
}

void GuiImageAsync::ThreadRemoveImage(GuiImageAsync *Image)
{
	LWP_MutexLock(ListLock);
	for(u32 i = 0; i < List.size(); ++i)
	{
		if(List[i] == Image)
		{
			List.erase(List.begin()+i);
			break;
		}
	}
	LWP_MutexUnlock(ListLock);
}

void GuiImageAsync::ClearQueue()
{
	LWP_MutexLock(ListLock);
	List.clear();
	LWP_MutexUnlock(ListLock);
}

void * GuiImageAsync::GuiImageAsyncThread(void *arg)
{
	while(!CloseThread)
	{
		LWP_MutexLock(ListLock);
		while(List.empty() && !CloseThread)
			LWP_CondWait(ListCond, ListLock);

		if(CloseThread)
		{
			LWP_MutexUnlock(ListLock);
			break;
		}

		//! InUse has to be set while the list is locked, the destructor relies on it
		GuiImageAsync *Image = List.front();
		InUse = Image;
		List.erase(List.begin());
		LWP_MutexUnlock(ListLock);

		if (!Image)
			continue;

		Image->imgData = Image->callback(Image->arg);

		if (Image->imgData && Image->imgData->GetImage())
		{
			Image->width = Image->imgData->GetWidth();
			Image->height = Image->imgData->GetHeight();
			Image->image = Image->imgData->GetImage();
		}

		LWP_MutexLock(ListLock);
		InUse = NULL;
		LWP_MutexUnlock(ListLock);
	}

	return NULL;
}

u32 GuiImageAsync::ThreadInit()
{
	if (Thread == LWP_THREAD_NULL)
	{
		LWP_MutexInit(&ListLock, false);
		LWP_CondInit(&ListCond);
		LWP_CreateThread(&Thread, GuiImageAsyncThread, NULL, NULL, 32768, 70);
	}
	return ++ThreadCount;
}

u32 GuiImageAsync::ThreadExit()
{
	//! We don't need to always shutdown and startup the thread, especially
	//! since this is a nested startup/shutdown from the gui thread.
	//! It's fine with being put to suspended only.
	/*
	if (--ThreadCount == 0)
	{
		CloseThread = true;
		LWP_ResumeThread(Thread);
		LWP_JoinThread(Thread, NULL);
		LWP_MutexUnlock(ListLock);
		LWP_MutexDestroy(ListLock);
		Thread = LWP_THREAD_NULL;
		ListLock = LWP_MUTEX_NULL;
		ListLock = LWP_MUTEX_NULL;
	}
	*/
	return --ThreadCount;
}

