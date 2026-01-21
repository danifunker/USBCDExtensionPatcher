// ===========================================================================
//    CDDVDPatcher.h
// ===========================================================================
#ifndef _H_CDDVDPatcher
#define _H_CDDVDPatcher
#pragma once

#include <LApplication.h>
#include <LWindow.h>
#include <LListener.h>

class CPatcherApp : public LApplication {
public:
    CPatcherApp();
    virtual ~CPatcherApp();
    
    virtual Boolean ObeyCommand(
                        CommandT inCommand,
                        void* ioParam = nil);
    
    virtual void FindCommandStatus(
                        CommandT inCommand,
                        Boolean& outEnabled,
                        Boolean& outUsesMark,
                        UInt16& outMark,
                        Str255 outName);

protected:
    virtual void StartUp();
    void RegisterClasses();
};

class CPatcherWindow : public LWindow, public LListener {
public:
    CPatcherWindow(LStream* inStream);
    
    virtual void FinishCreateSelf();
    virtual void ListenToMessage(MessageT inMessage, void* ioParam);
    
    void DoPatch();
    Boolean CheckAppleCDDriver(FSSpec& fileSpec);
    Boolean HasDRVRResources(short refNum);
    OSErr PatchFile(FSSpec& sourceSpec);
    OSErr FileCopy(FSSpec* source, FSSpec* dest);
};

#endif // _H_CDDVDPatcher
