#include "CDDVDPatcher.h"
#include <LGrowZone.h>
#include <LWindow.h>
#include <LCaption.h>
#include <LStdControl.h>
#include <LPushButton.h>
#include <PP_Messages.h>
#include <PP_Resources.h>
#include <UDrawingState.h>
#include <UMemoryMgr.h>
#include <URegistrar.h>
#include <UDesktop.h>
#include <UReanimator.h>

// Navigation Services
#include <Navigation.h>

// Toolbox includes
#include <Files.h>
#include <Resources.h>
#include <Folders.h>
#include <Script.h>
#include <Dialogs.h>
#include <string.h>

const ResType kDRVRType = 'DRVR';
const ResType kVersType = 'vers';
const ResType kSTRType = 'STR ';

// ===== CPatcherApp Implementation =====

CPatcherApp::CPatcherApp() {
    RegisterClasses();
}

CPatcherApp::~CPatcherApp() {
}

void CPatcherApp::StartUp() {
    ObeyCommand(cmd_New, nil);
}

Boolean CPatcherApp::ObeyCommand(CommandT inCommand, void* ioParam) {
    Boolean cmdHandled = true;
    
    switch (inCommand) {
        case cmd_New: {
            LWindow* theWindow = LWindow::CreateWindow(128, this);
            ThrowIfNil_(theWindow);
            theWindow->Show();
            break;
        }
        default: {
            cmdHandled = LApplication::ObeyCommand(inCommand, ioParam);
            break;
        }
    }
    return cmdHandled;
}

void CPatcherApp::FindCommandStatus(CommandT inCommand, Boolean& outEnabled,
                                     Boolean& outUsesMark, UInt16& outMark, Str255 outName) {
    switch (inCommand) {
        case cmd_New: {
            outEnabled = true;
            break;
        }
        default: {
            LApplication::FindCommandStatus(inCommand, outEnabled, outUsesMark, outMark, outName);
            break;
        }
    }
}

void CPatcherApp::RegisterClasses() {
    RegisterClass_(LWindow);
    RegisterClass_(LCaption);
    RegisterClass_(CPatcherWindow);
    RegisterClass_(LStdButton);
}

// ===== CPatcherWindow Implementation =====

CPatcherWindow::CPatcherWindow(LStream* inStream) : LWindow(inStream) {
}

void CPatcherWindow::FinishCreateSelf() {
    LWindow::FinishCreateSelf();
    
    LControl* patchBtn = dynamic_cast<LControl*>(FindPaneByID('PTCH'));
    if (patchBtn) patchBtn->AddListener(this);
    
    UReanimator::LinkListenerToControls(this, this, 128);
}

void CPatcherWindow::ListenToMessage(MessageT inMessage, void* ioParam) {
    if (inMessage == 'PTCH') {
        DoPatch();
    }
}

Boolean CPatcherWindow::CheckAppleCDDriver(FSSpec& fileSpec) {
    short refNum = FSpOpenResFile(&fileSpec, fsRdPerm);
    if (refNum == -1) return false;
    
    UseResFile(refNum);
    Handle strHdl = Get1Resource(kSTRType, 1001);
    Boolean isAppleCD = false;
    
    if (strHdl) {
        HLock(strHdl);
        unsigned char* pstr = (unsigned char*)*strHdl;
        if (pstr[0] >= 8) {
            char temp[256];
            BlockMoveData(pstr + 1, temp, pstr[0]);
            temp[pstr[0]] = 0;
            if (strstr(temp, "Apple CD") != NULL) {
                isAppleCD = true;
            }
        }
        HUnlock(strHdl);
    }
    
    CloseResFile(refNum);
    return isAppleCD;
}

Boolean CPatcherWindow::HasDRVRResources(short refNum) {
    UseResFile(refNum);
    short count = Count1Resources(kDRVRType);
    return (count > 0);
}

OSErr CPatcherWindow::FileCopy(FSSpec* source, FSSpec* dest) {
    OSErr err;
    short srcRef, dstRef;
    long count;
    Ptr buffer;
    
    // Get source file info
    FInfo fInfo;
    err = FSpGetFInfo(source, &fInfo);
    if (err != noErr) return err;
    
    // Open source data fork
    err = FSpOpenDF(source, fsRdPerm, &srcRef);
    if (err != noErr) return err;
    
    // Create destination
    FSpDelete(dest);
    err = FSpCreate(dest, fInfo.fdCreator, fInfo.fdType, smSystemScript);
    if (err != noErr && err != dupFNErr) {
        FSClose(srcRef);
        return err;
    }
    
    err = FSpOpenDF(dest, fsWrPerm, &dstRef);
    if (err != noErr) {
        FSClose(srcRef);
        return err;
    }
    
    // Copy data fork
    GetEOF(srcRef, &count);
    if (count > 0) {
        buffer = NewPtr(count);
        if (buffer) {
            FSRead(srcRef, &count, buffer);
            FSWrite(dstRef, &count, buffer);
            DisposePtr(buffer);
        }
    }
    
    FSClose(srcRef);
    FSClose(dstRef);
    
    // Copy resource fork
    short srcRes = FSpOpenResFile(source, fsRdPerm);
    if (srcRes != -1) {
        FSpCreateResFile(dest, fInfo.fdCreator, fInfo.fdType, smSystemScript);
        short dstRes = FSpOpenResFile(dest, fsWrPerm);
        
        if (dstRes != -1) {
            UseResFile(srcRes);
            short numTypes = Count1Types();
            
            for (short i = 1; i <= numTypes; i++) {
                ResType theType;
                Get1IndType(&theType, i);
                short numRes = Count1Resources(theType);
                
                for (short j = 1; j <= numRes; j++) {
                    Handle resHdl = Get1IndResource(theType, j);
                    if (resHdl) {
                        ResType type;
                        short id;
                        Str255 name;
                        GetResInfo(resHdl, &id, &type, name);
                        
                        DetachResource(resHdl);
                        UseResFile(dstRes);
                        AddResource(resHdl, type, id, name);
                        WriteResource(resHdl);
                        UseResFile(srcRes);
                    }
                }
            }
            
            CloseResFile(dstRes);
        }
        CloseResFile(srcRes);
    }
    
    return noErr;
}

OSErr CPatcherWindow::PatchFile(FSSpec& sourceSpec) {
    OSErr err;
    FSSpec destSpec;
    
    // Create destination name
    Str255 newName;
    BlockMoveData(sourceSpec.name, newName, sourceSpec.name[0] + 1);
    unsigned char* suffix = "\p USBODE";
    if (newName[0] + suffix[0] > 31) {
        newName[0] = 31 - suffix[0];
    }
    BlockMoveData(suffix + 1, newName + newName[0] + 1, suffix[0]);
    newName[0] += suffix[0];
    
    // Find Extensions folder
    short sysVRefNum;
    long sysDirID;
    err = FindFolder(kOnSystemDisk, kSystemFolderType, kDontCreateFolder,
                     &sysVRefNum, &sysDirID);
    if (err != noErr) {
        StandardAlert(kAlertStopAlert, "\pCouldn't find Extensions folder", NULL, NULL, NULL);
        return err;
    }
    
    // Get/create Extensions (Disabled) folder
    FSSpec disabledFolder;
    err = FSMakeFSSpec(sysVRefNum, sysDirID, "\pExtensions (Disabled)", &disabledFolder);
    
    if (err == fnfErr) {
        // Create the folder
        long newDirID;
        err = FSpDirCreate(&disabledFolder, smSystemScript, &newDirID);
        if (err != noErr) {
            StandardAlert(kAlertStopAlert, "\pCouldn't create Extensions (Disabled) folder", NULL, NULL, NULL);
            return err;
        }
        // Refresh FSSpec with created folder
        err = FSMakeFSSpec(sysVRefNum, sysDirID, "\pExtensions (Disabled)", &disabledFolder);
    }
    
    if (err != noErr) {
        StandardAlert(kAlertStopAlert, "\pCouldn't access Extensions (Disabled) folder", NULL, NULL, NULL);
        return err;
    }
    
    // Get the directory ID of Extensions (Disabled)
    CInfoPBRec pb;
    pb.dirInfo.ioNamePtr = disabledFolder.name;
    pb.dirInfo.ioVRefNum = disabledFolder.vRefNum;
    pb.dirInfo.ioDrDirID = disabledFolder.parID;
    pb.dirInfo.ioFDirIndex = 0;
    err = PBGetCatInfoSync(&pb);
    if (err != noErr) {
        StandardAlert(kAlertStopAlert, "\pCouldn't get folder info", NULL, NULL, NULL);
        return err;
    }
    
    long disabledDirID = pb.dirInfo.ioDrDirID;
    
    // Create FSSpec for destination in Extensions (Disabled)
    err = FSMakeFSSpec(disabledFolder.vRefNum, disabledDirID, newName, &destSpec);
    if (err != fnfErr && err != noErr) {
        StandardAlert(kAlertStopAlert, "\pCouldn't create destination file spec", NULL, NULL, NULL);
        return err;
    }
    
    // Copy file directly to Extensions (Disabled)
    err = FileCopy(&sourceSpec, &destSpec);
    if (err != noErr) {
        StandardAlert(kAlertStopAlert, "\pFile copy failed", NULL, NULL, NULL);
        return err;
    }
    
    StandardAlert(kAlertNoteAlert, "\pFile copied to Extensions (Disabled)", NULL, NULL, NULL);
    
    // Open resource fork for modification
    short refNum = FSpOpenResFile(&destSpec, fsRdWrPerm);
    if (refNum == -1) {
        StandardAlert(kAlertStopAlert, "\pCouldn't open resource fork", NULL, NULL, NULL);
        return ResError();
    }
    
    UseResFile(refNum);
    
    // Check for DRVR resources
    if (!HasDRVRResources(refNum)) {
        CloseResFile(refNum);
        FSpDelete(&destSpec);
        StandardAlert(kAlertStopAlert, "\pNo DRVR resources found", NULL, NULL, NULL);
        return paramErr;
    }
    
    // StandardAlert(kAlertNoteAlert, "\pFound DRVR resources", NULL, NULL, NULL);
    
    // Remove all DRVR resources
    short count = Count1Resources(kDRVRType);
    for (short i = count; i >= 1; i--) {
        Handle drvrHdl = Get1IndResource(kDRVRType, i);
        if (drvrHdl) {
            RemoveResource(drvrHdl);
            DisposeHandle(drvrHdl);
        }
    }
    
    // StandardAlert(kAlertNoteAlert, "\pRemoved DRVR resources", NULL, NULL, NULL);
    
    // Modify vers resource
    Handle versHdl = Get1Resource(kVersType, 1);
    if (versHdl) {
        HLock(versHdl);
        Size versSize = GetHandleSize(versHdl);
        if (versSize >= 6) {
            unsigned char* versData = (unsigned char*)*versHdl + 6;
            Str255 shortVers;
            BlockMoveData(versData, shortVers, versData[0] + 1);
            
            unsigned char* vSuffix = "\p-USBODE";
            if (shortVers[0] + vSuffix[0] <= 255) {
                BlockMoveData(vSuffix + 1, shortVers + shortVers[0] + 1, vSuffix[0]);
                shortVers[0] += vSuffix[0];
                BlockMoveData(shortVers, versData, shortVers[0] + 1);
            }
        }
        HUnlock(versHdl);
        ChangedResource(versHdl);
        WriteResource(versHdl);
        // StandardAlert(kAlertNoteAlert, "\pModified version", NULL, NULL, NULL);
    }
    
    // Modify STR resource
    Handle strHdl = Get1Resource(kSTRType, 1001);
    if (strHdl) {
        HLock(strHdl);
        unsigned char* pstr = (unsigned char*)*strHdl;
        Str255 newStr;
        BlockMoveData(pstr, newStr, pstr[0] + 1);
        
        unsigned char* mod = "\p USBODE MOD";
        if (newStr[0] + mod[0] <= 255) {
            BlockMoveData(mod + 1, newStr + newStr[0] + 1, mod[0]);
            newStr[0] += mod[0];
            SetHandleSize(strHdl, newStr[0] + 1);
            BlockMoveData(newStr, *strHdl, newStr[0] + 1);
        }
        HUnlock(strHdl);
        ChangedResource(strHdl);
        WriteResource(strHdl);
        // StandardAlert(kAlertNoteAlert, "\pModified STR resource", NULL, NULL, NULL);
    }
    
    UpdateResFile(refNum);
    CloseResFile(refNum);
    
    // StandardAlert(kAlertNoteAlert, "\pPatch complete!", NULL, NULL, NULL);
    
    return noErr;
}

void CPatcherWindow::DoPatch() {
    FSSpec fileSpec;
    NavReplyRecord reply;
    NavDialogOptions options;
    NavGetDefaultDialogOptions(&options);
    
    BlockMoveData("\pSelect Apple CD/DVD Driver extension:", options.message, 39);
    options.message[0] = 38;
    
    OSErr err = NavGetFile(NULL, &reply, &options, NULL, NULL, NULL, NULL, NULL);
    
    if (err == noErr && reply.validRecord) {
        AEKeyword keyword;
        DescType actualType;
        Size actualSize;
        
        err = AEGetNthPtr(&reply.selection, 1, typeFSS, &keyword, &actualType,
                         &fileSpec, sizeof(FSSpec), &actualSize);
        
        if (err == noErr) {
            Str255 origName;
            BlockMoveData(fileSpec.name, origName, fileSpec.name[0] + 1);
            
            if (!CheckAppleCDDriver(fileSpec)) {
                SysBeep(1);
                StandardAlert(kAlertStopAlert, "\pThis is not an Apple CD/DVD Driver extension.", 
                              NULL, NULL, NULL);
            } else {
                err = PatchFile(fileSpec);
                
                if (err == paramErr) {
                    StandardAlert(kAlertStopAlert, "\pNo DRVR resources found in this file.", 
                                  NULL, NULL, NULL);
                } else if (err == noErr) {
                    StandardAlert(kAlertNoteAlert, "\pPatch complete! Use Extensions Manager to disable the original driver and enable the USBODE patched version.",
                                  NULL, NULL, NULL);
                } else {
                    SysBeep(1);
                    StandardAlert(kAlertStopAlert, "\pPatch operation failed.", 
                                  NULL, NULL, NULL);
                }
            }
        }
        NavDisposeReply(&reply);
    }
}

// ===== Main =====

int main()
{
    // Set Debugging options
    SetDebugThrow_(debugAction_Alert);
    SetDebugSignal_(debugAction_Alert);
    
    // Initialize Memory Manager
    InitializeHeap(3);
    
    // Initialize standard Toolbox managers
    UQDGlobals::InitializeToolbox();
    
    // Install a GrowZone
    new LGrowZone(20000);
    
    // Create the application object and run
    CPatcherApp theApp;
    theApp.Run();
    
    return 0;
}
