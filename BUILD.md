This is an open source Classic Mac project, so a lot of the dependencies are proprietary CodeWarrior/Metrowerks files.

In order to create this project perform the following steps:

1. Install CodeWarrior 8.0 and update to the latest 8.3 patches
1. Open CodeWarrior IDE and Create a new project by going to File -> New. Select MacOS PowerPlant Stationary. Project Name should be USBODE Patcher
1. In the Project Stationary screen, select MacOS Classic -> MacOS Classic -> Basic.
1. Add the NavigationLib dependency to the project by clicking on Project -> Add Files -> (Path CodeWarriors is Installed to) -> Metrowerks CodeWarrior -> MacOS Support -> Universal -> Stub Libraries -> NavigationLib. Add this to all targets.
1. Import the files in Source and Resources from this project into the Source and Resources folders inside the new project. Files may lose their typing due to the way how this repository was uploaded initially, for reference here are is the file typing matrix for each file extension (to change this, use ResEdit and open each file individually):

```
├── Resources
│   ├── AppResources.ppob -> Type rsrc Creator: MWC2
│   └── AppResources.rsrc -> Type RSRC Creator: Doug
├── Source
│   ├── CDDVDPatcher.cp -> Type: TEXT Creator: CWIE
│   └── CDDVDPatcher.h -> Type: TEXT Creator: CWIE
└── USBODE Patcher -> Type: MMPr Creator: CWIE
```

The files should now be able to build correctly in CodeWorks 8.3.