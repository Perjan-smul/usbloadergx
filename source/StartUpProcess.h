#ifndef STARTUPPROCESS_H_
#define STARTUPPROCESS_H_

#include "GUI/gui.h"
#include "GUI/StartUpFader.hpp"

class StartUpProcess : public StartUpFader::Screen
{
public:
	static int Run(int argc, char *argv[]);

private:
	StartUpProcess();
	~StartUpProcess();
	void LoadIOS(u8 ios, bool boot);
	int Execute(bool quickGameBoot, bool isBadBoot);
	int FinalizeExecute();
	bool USBSpinUp();
	void SetTextf(const char *format, ...);
	void SetMessage(const char *text);
	void DrawFrame(int messageAlpha, bool showCancel);
	static int ParseArguments(int argc, char *argv[]);
	static int QuickGameBoot(const char *gameID);
	int AutobootDisc();

	StartUpFader fader;

	GuiImageData *GXImageData;
	GuiImage *background;
	GuiImage *GXImage;
	GuiText *titleTxt;
	GuiText *messageTxt;
	GuiText *versionTxt;
	GuiText *cancelTxt;
	GuiButton *cancelBtn;
	GuiButton *sdmodeBtn;
	GuiTrigger *trigB;
	GuiTrigger *trigA;
};

#endif
