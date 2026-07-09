#include "stdafx.h"
#include "SysInfoDefs.h"
#include "winioctl.h"
#include "windows.h"

CString DetermineIEVer()
{
	CString Ver="Cannot extract version number of Internet Explorer";

	HINSTANCE hBrowser;
	hBrowser=LoadLibrary(_T("shdocvw.dll"));

	if (hBrowser)
	{
		HRESULT hr=S_OK;
		DLLGETVERSIONPROC pDllGetVersion;

		pDllGetVersion=(DLLGETVERSIONPROC) GetProcAddress(hBrowser,_T("DllGetVersion"));

		if (pDllGetVersion)
		{
			DLLVERSIONINFO dvi;
			ZeroMemory(&dvi,sizeof(dvi));
			dvi.cbSize=sizeof(dvi);

			hr= (*pDllGetVersion) (&dvi);

			if (SUCCEEDED(hr))
			{
				Ver.Format("%ld.%ld, Build Number: %ld",dvi.dwMajorVersion,
										 dvi.dwMinorVersion,
										 dvi.dwBuildNumber);

			}
		}
	}

	FreeLibrary(hBrowser);

	return Ver;
}

CString QueryHardDisks()
{
	int index=0;
	HANDLE hDevice;
	CString Result;
	CString HardDisk;
	DWORD junk;
	DISK_GEOMETRY pdg;

	HardDisk.Format("\\\\.\\PhysicalDrive%d",index);

	hDevice=CreateFile(HardDisk,0,FILE_SHARE_READ | FILE_SHARE_WRITE,
						NULL,OPEN_EXISTING,0,NULL);

	if (hDevice==INVALID_HANDLE_VALUE)
		Result="Error: Can not Query Hard Disk Drives.";

	while (hDevice!=INVALID_HANDLE_VALUE)
	{
		BOOL bResult=DeviceIoControl(hDevice,IOCTL_DISK_GET_DRIVE_GEOMETRY,
									NULL,0,
									&pdg,sizeof(DISK_GEOMETRY),
									&junk,
									(LPOVERLAPPED) NULL);

		if (bResult)
		{
			CString Temp;
			Temp.Format("--- Hard Disk No. %d ---\r\n",index+1);
			Result+=Temp;

			Temp.Format("Cylinders: %I64d\r\n",pdg.Cylinders);
			Result+=Temp;

			Temp.Format("Tracks per cylinder: %ld\r\n",(ULONG) pdg.TracksPerCylinder);
			Result+=Temp;

			Temp.Format("Sectors per track: %ld\r\n",(ULONG) pdg.SectorsPerTrack);
			Result+=Temp;

			Temp.Format("Bytes per sector: %ld\r\n",(ULONG) pdg.BytesPerSector);
			Result+=Temp;

			ULONGLONG DiskSize=pdg.Cylinders.QuadPart * (ULONG) pdg.TracksPerCylinder * 
				(ULONG) pdg.SectorsPerTrack * (ULONG) pdg.BytesPerSector;
			
			Temp.Format("Total size: %I64d (Bytes) -> %I64d (MB) -> %I64d (GB)\r\n\r\n",DiskSize,
				DiskSize/1024/1024, DiskSize/1024/1024/1024);
			Result+=Temp;
		}


		CloseHandle(hDevice);

		index++;
		HardDisk.Format("\\\\.\\PhysicalDrive%d",index);
		hDevice=CreateFile(HardDisk,0,FILE_SHARE_READ|FILE_SHARE_WRITE,
							NULL,OPEN_EXISTING,0,NULL);
	}

	CString Temp;
	Temp.Format("Number of Hard Disk Drives: %d\r\n\r\n",index);
	Result=Temp+Result;
	
	return Result;
}

CString QueryDriveSpace()
{
	ULARGE_INTEGER AvailableToCaller, Disk, Free;
	CString Result, Temp;

	for (int iCounter=0;iCounter<MAX_OF_HARD_DISKS;iCounter++)
	{
		if (GetDriveType(HardDiskLetters[iCounter])==DRIVE_FIXED)
		{
			if (GetDiskFreeSpaceEx(HardDiskLetters[iCounter],&AvailableToCaller,
									&Disk, &Free))
			{
				Temp.Format("*** Hard Disk: (%s) ***\r\n",HardDiskLetters[iCounter]);
				Result+=Temp;

				Temp.Format("Total size: %I64d (MB)\r\n",Disk.QuadPart/1024/1024);
				Result+=Temp;

				ULONGLONG Used=Disk.QuadPart-Free.QuadPart;
				Temp.Format("Used: %I64d (MB)\r\n",Used/1024/1024);
				Result+=Temp;

				Temp.Format("Free: %I64d (MB)\r\n",Free.QuadPart/1024/1024);
				Result+=Temp;
			}

			char Label[256]="";
			char FS[256]="";
			DWORD SerialNumber=0, MaxFileLen=0, FileSysFlag=0;
			
			if (GetVolumeInformation(HardDiskLetters[iCounter], Label, 256, &SerialNumber,
				&MaxFileLen, &FileSysFlag, FS, 256))
			{
				Temp.Format("%X", SerialNumber);
				Temp=CString("Serial Number: ") + Temp.Left(4) + 
					CString("-") + Temp.Right(4) + CString("\r\n");
				Result+=Temp;
			
				Temp.Format("Max of File Length Support: %d\r\n", MaxFileLen);
				Result+=Temp;

				Temp.Format("File System: %s\r\n\r\n", FS);
				Result+=Temp;
			}
		}
	}

	return Result;
}

CString QueryCDDrive()
{
	CString Result;
	CString Temp;
	int NumofCDDrive=0;
	BOOL bFlag=FALSE;
	for (int iCounter=0;iCounter<MAX_OF_HARD_DISKS;iCounter++)
	{
		if (GetDriveType(HardDiskLetters[iCounter])==DRIVE_CDROM)
		{
			NumofCDDrive++;
			bFlag=TRUE;
			Temp.Format("CD Drive letter: (%s)\r\n",HardDiskLetters[iCounter]);
			Result+=Temp;
		}
	}

	if (bFlag)
		Temp.Format("Number of CD Drive(s) found: %d\r\n",NumofCDDrive);
	else
		Temp="No CD drive found.\r\n";

	Result=Temp+Result;

	return Result;
}

CString QueryTotalRAM()
{
	CString Response;
	MEMORYSTATUS memoryStatus;
	ZeroMemory(&memoryStatus,sizeof(MEMORYSTATUS));
	memoryStatus.dwLength = sizeof (MEMORYSTATUS);
	
	::GlobalMemoryStatus (&memoryStatus);
	
	CString Temp;
	Temp.Format("Installed RAM: %ldMB",(DWORD) ceil((long double)memoryStatus.dwTotalPhys/1024/1024));
	Response=Temp;
	
	Temp.Format("<br>Memory Available: %ldKB",(DWORD) (memoryStatus.dwAvailPhys/1024));
	Response+=Temp;
	
	Temp.Format("<br>Precent of used RAM: %%%ld",memoryStatus.dwMemoryLoad);
	Response+=Temp;

	return Response;
}

CString QueryFreeRAM()
{
	CString Response;
	MEMORYSTATUS memoryStatus;
	ZeroMemory(&memoryStatus,sizeof(MEMORYSTATUS));
	memoryStatus.dwLength = sizeof (MEMORYSTATUS);
	
	::GlobalMemoryStatus (&memoryStatus);
	
	Response.Format("%%%ld",100-memoryStatus.dwMemoryLoad);
	
	return Response;
}

CString QueryUserName()
{
	CString Response;
	char UserName[UNLEN + 1]="";
	DWORD Size=UNLEN+1;
	if (GetUserName(UserName,&Size)!=0)
		Response.Format("%s",UserName);
	else
		Response="Error: Cannot recognize user name.";
	
	return Response;
}

CString QueryComputerName()
{
	CString Response;
	char ComputerName[MAX_COMPUTERNAME_LENGTH+1]="";
	DWORD Size=MAX_COMPUTERNAME_LENGTH+1;
	if (GetComputerName(ComputerName,&Size)!=0)
		Response.Format("%s",ComputerName);
	else
		Response="Error: Cannot recognize computer name.";

	return Response;
}

CString QueryCPUInfo()
{
	CString Response;
	SYSTEM_INFO SysInfo;
	int nProcessors = 0;
	
	// Get the number of processors in the system.
	ZeroMemory (&SysInfo, sizeof (SYSTEM_INFO));
	GetSystemInfo (&SysInfo);
	
	// Number of physical processors in a non-Intel system
	// or in a 32-bit Intel system with Hyper-Threading technology disabled
	nProcessors = SysInfo.dwNumberOfProcessors;
	Response.Format("%d",nProcessors);
	
	return Response;
}

#if IDE_VS6

CString QueryCPUSpeed()
{
	CString Response;
	CPUInfo cpu;
	
	Response.Format("%d MHz",cpu.GetProcessorClockFrequency());
	return Response;
}

CString QueryCPUID()
{
	CString Response;
	CPUInfo cpu;
	if (cpu.DoesCPUSupportCPUID())
	{
		Response="Vendor ID: ";
		Response+=cpu.GetVendorID();
		Response+="<br>CPU Type ID: ";
		Response+=cpu.GetTypeID();
		Response+="<br>Family ID: ";
		Response+=cpu.GetFamilyID();
		Response+="<br>Model ID: ";
		Response+=cpu.GetModelID();
		Response+="<br>Stepping Code: ";
		Response+=cpu.GetSteppingCode();
		Response+="<br>Brand ID: ";
		Response+=cpu.GetExtendedProcessorName();
	}
	else
	{
		Response="Error: CPU does not support CPUID.";
	}
	
	return Response;
}

CString QueryCPUVendorID()
{
	CString Response;
	CPUInfo cpu;
	if (cpu.DoesCPUSupportCPUID())
	{
		Response+="Vendor ID: ";
		Response+=cpu.GetVendorID();
		Response+="\r\nBrand ID: ";
		Response+=cpu.GetExtendedProcessorName();
	}
	else
	{
		Response="Error: CPU does not support CPUID.";
	}
	
	return Response;
}

#endif

CString QueryResolution()
{
	CString Response;
	int iWidth=GetSystemMetrics(SM_CXSCREEN);
	int iHeight=GetSystemMetrics(SM_CYSCREEN);
	
	Response.Format("Screen resolution: %dx%d\r\n"
		"Width: %d pixels\r\n"
		"Height: %d pixels",
		iWidth,iHeight,iWidth,iHeight);
	
	return Response;
}

CString QueryPixelDepth()
{
	CString Response;
	DEVMODE DevMode;
	DevMode.dmSize=sizeof(DEVMODE);
	
	if (EnumDisplaySettings(NULL,ENUM_CURRENT_SETTINGS,&DevMode))
	{
		CString temp;
		Response.Format("Color depth: %ld Bits per pixel.",DevMode.dmBitsPerPel);
		
		temp.Format("\r\nPixel Width: %ld",DevMode.dmPelsWidth);
		Response+=temp;
		
		temp.Format("\r\nPixel Height: %ld",DevMode.dmPelsHeight);
		Response+=temp;
		
		temp.Format("\r\nRefresh frequency: %d Hz",DevMode.dmDisplayFrequency);
		Response+=temp;
	}
	else
		Response="Error: can not enumerate display settings.";
	
	return Response;
}


CString QueryOS()
{
	CString Response;
	OS_VERSION_INFO osvi;
	char sText[512]="";
	char sBuf[100]="";
	ZeroMemory(&osvi,sizeof(OS_VERSION_INFO));
	
	if (GetOSVersion(&osvi))
	{                                           
		_stprintf_s(sText,  _T("Emulated OS: "));
		
		switch (osvi.dwEmulatedPlatformId)
		{
		case PLATFORM_DOS:               
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Dos"));
				break;
			}
		case PLATFORM_WINDOWS31:         
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Windows"));
				break;
			}
		case PLATFORM_WINDOWSFW:         
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Windows For Workgroups"));
				break; 
			}
		case PLATFORM_WIN32S:
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Win32s"));
				break; 
			}
		case PLATFORM_WINDOWS_CE:
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Windows CE"));
				break;
			}
		case PLATFORM_WINDOWS:
			{
				if (IsWindows95(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 95"));
				else if (IsWindows95SP1(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 95 SP1"));
				else if (IsWindows95OSR2(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 95 OSR2"));
				else if (IsWindows98(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 98"));
				else if (IsWindows98SP1(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 98 SP1"));
				else if (IsWindows98SE(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 98 Second Edition"));
				else
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows ??"));
				break;
			}
		case PLATFORM_NT_WORKSTATION:
			{
				if (IsWindows2000(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 2000 Professional"));
				else
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows NT Workstation"));
				break;
			}
		case PLATFORM_NT_PRIMARY_DOMAIN_CONTROLLER:         
			{
				if (IsWindows2000(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 2000 Server (Acting as Primary Domain Controller)"));
				else
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows NT Server (Acting as Primary Domain Controller)"));
				break;
			}
		case PLATFORM_NT_BACKUP_DOMAIN_CONTROLLER:         
			{
				if (IsWindows2000(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 2000 Server (Acting as Backup Domain Controller)"));
				else
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows NT Server (Acting as Backup Domain Controller)"));
				break;
			}
		case PLATFORM_NT_STAND_ALONE_SERVER:
			{
				if (IsWindows2000(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 2000 Server (Acting as Standalone Sever)"));
				else
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows NT Server (Acting as Standalone Sever)"));
				break;
			}
		case PLATFORM_WINDOWS_TERMINAL_SERVER:
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Windows NT Terminal Server"));
				break;
			}
		case PLATFORM_NT_ENTERPRISE_SERVER:
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Windows NT Enterprise Edition"));
				break;
			}
		default: 
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Unknown OS"));
				break;
			}
		}                     
		_tcscat_s(sText, sBuf);
		_stprintf_s(sBuf, sizeof(sBuf), _T(" v%d."), osvi.dwEmulatedMajorVersion);
		_tcscat_s(sText, sBuf);     
		_stprintf_s(sBuf, sizeof(sBuf), _T("%02d "), osvi.dwEmulatedMinorVersion);
		_tcscat_s(sText,  sBuf);                           
		if (osvi.dwEmulatedBuildNumber)
		{
			_stprintf_s(sBuf, sizeof(sBuf), _T("Build:%d"), osvi.dwEmulatedBuildNumber);
			_tcscat_s(sText,  sBuf);           
		}
		if (osvi.wEmulatedServicePack)       
		{
			_stprintf_s(sBuf, sizeof(sBuf), _T(" Service Pack:%d"), osvi.wEmulatedServicePack);
			_tcscat_s(sText,  sBuf);
		}                            
		_tcscat_s(sText,  _T(" \r\n"));        
		
		_stprintf_s(sBuf, sizeof(sBuf), _T("Underlying OS: "));
		_tcscat_s(sText,  sBuf);
		
		switch (osvi.dwUnderlyingPlatformId)
		{
		case PLATFORM_DOS:               
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Dos"));
				break;
			}
		case PLATFORM_WINDOWS31:         
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Windows"));
				break;
			}
		case PLATFORM_WINDOWSFW:         
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Windows For Workgroups"));
				break;
			}
		case PLATFORM_WIN32S:            
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Win32s"));
				break;
			}
		case PLATFORM_WINDOWS_CE:            
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Windows CE"));
				break;
			}
		case PLATFORM_WINDOWS:           
			{
				if (IsWindows95(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 95"));
				else if (IsWindows95SP1(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 95 SP1"));
				else if (IsWindows95OSR2(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 95 OSR2"));
				else if (IsWindows98(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 98"));
				else if (IsWindows98SP1(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 98 SP1"));
				else if (IsWindows98SE(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 98 Second Edition"));
				else
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows ??"));
				break;
			}
		case PLATFORM_NT_WORKSTATION:    
			{
				if (IsWindows2000(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 2000 Professional"));
				else
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows NT Workstation"));
				break;
			}
		case PLATFORM_NT_PRIMARY_DOMAIN_CONTROLLER:         
			{
				if (IsWindows2000(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 2000 Server (Acting as Primary Domain Controller)"));
				else
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows NT Server (Acting as Primary Domain Controller)"));
				break;
			}
		case PLATFORM_NT_BACKUP_DOMAIN_CONTROLLER:         
			{
				if (IsWindows2000(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 2000 Server (Acting as Backup Domain Controller)"));
				else
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows NT Server (Acting as Backup Domain Controller)"));
				break;
			}
		case PLATFORM_NT_STAND_ALONE_SERVER:
			{
				if (IsWindows2000(&osvi))
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows 2000 Server (Acting as Standalone Sever)"));
				else
					_stprintf_s(sBuf, sizeof(sBuf), _T("Windows NT Server (Acting as Standalone Sever)"));
				break;
			}
		case PLATFORM_WINDOWS_TERMINAL_SERVER:
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Windows NT Terminal Server"));
				break;
			}
		case PLATFORM_NT_ENTERPRISE_SERVER:
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Windows NT Enterprise Edition"));
				break;
			}
		default:                         
			{
				_stprintf_s(sBuf, sizeof(sBuf), _T("Unknown OS"));
				break;
			}
		}                                      
		_tcscat_s(sText,  sBuf);        
		_stprintf_s(sBuf, sizeof(sBuf), _T(" v%d."), osvi.dwUnderlyingMajorVersion);
		_tcscat_s(sText,  sBuf);     
		_stprintf_s(sBuf, sizeof(sBuf), _T("%02d "), osvi.dwUnderlyingMinorVersion);
		_tcscat_s(sText,  sBuf);          
		if (osvi.dwUnderlyingBuildNumber)
		{
			_stprintf_s(sBuf, sizeof(sBuf), _T("Build:%d"), osvi.dwUnderlyingBuildNumber);
			_tcscat_s(sText,  sBuf);
		}
		if (osvi.wUnderlyingServicePack)       
		{
			_stprintf_s(sBuf, sizeof(sBuf), _T(" Service Pack:%d"), osvi.wUnderlyingServicePack);
			_tcscat_s(sText,  sBuf);
		}                    
		_tcscat_s(sText,  _T(" \n"));    
  }
  else
	  _stprintf_s(sText, sizeof(sText), _T("Failed in call to GetOSVersion\n"));
  
  Response=sText;
  
  return Response;
}

CString QueryLocalIPAddress()
{
	WORD wVersionRequested;
    WSADATA wsaData;
    char name[255];
    CString IP;
	PHOSTENT hostinfo;
	wVersionRequested = MAKEWORD(2,0);
	
	if (WSAStartup(wVersionRequested, &wsaData)==0)
	{
		if(gethostname(name, sizeof(name))==0)
		{
			if((hostinfo=gethostbyname(name)) != NULL)
			{
				IP = inet_ntoa(*(struct in_addr*)* hostinfo->h_addr_list);
			}
		}
		
		WSACleanup();
	} 
	
	IP=(LPCTSTR) "IP Address: " + IP;
	
	return (IP);
}

CString QueryDirectory(char* sFolder,int iFolder)
{
	CString Response;
	char path[MAX_PATH];
	if (SHGetSpecialFolderPath(NULL,path,iFolder,FALSE))
		Response.Format("%s Directory=\r\n   %s\r\n",sFolder,path);
	else
		Response="Error: Folder not found.";

	return Response;
}

CString GetCommandError()
{
	CString Result;

	DWORD dwError=GetLastError();
	LPVOID lpMsgBuf;
	FormatMessage( 
		FORMAT_MESSAGE_ALLOCATE_BUFFER | 
		FORMAT_MESSAGE_FROM_SYSTEM | 
		FORMAT_MESSAGE_IGNORE_INSERTS,
		NULL,
		dwError,
		MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), // Default language
		(LPTSTR) &lpMsgBuf,
		0,
		NULL 
		);
	
	Result.Format("Error: %s\r\n",(char*) lpMsgBuf);
	LocalFree( lpMsgBuf );

	return Result;
}

