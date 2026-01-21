Patch Apple CD/DVD Driver to disable IDE/SCSI devices so that USB Optical Disk drives become to the primary/default.

Using this patch resolves many games with CD Audio (but not all of them).

This has only been tested with Apple CD/DVD Driver 1.4.8 but should work with many more versions, please report your findings under issues.

How to use:
1. Download patch to Classic Mac, or use the ISO included to load via USBODE.
1. Execute the patch, then click on "Patch Extension...", and select the Apple CD/DVD Driver from `System Folder:Extensions`.
1. The patch will copy the Apple CD/DVD Driver to `System Folder:Disabled Extensions` and make the modifications required.
1. Once the Patch is compete, press OK, then exit the patch (File -> Quit).
1. Load the Extensions Manager (Apple Menu -> Control Panels -> Extensions Manager). Uncheck Apple CD/DVD Driver, and select Apple CD/DVD Driver USBODE. Restart the system.

Be aware this disables the IDE/SCSI devices. To re-enable those devices and stop using a USB Optical Drive as the primary disk drive:

1. Load the Extensions Manager (Apple Menu -> Control Panels -> Extensions Manager). Uncheck Apple CD/DVD Driver USBODE, and select Apple CD/DVD Driver. Restart the system.