#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int spinIdx = 0;
static const char spinChars[] = "|/-\\";
static const char* currentTask = "";

void spin() {
    printf("\r  [%c] %s...  ", spinChars[spinIdx % 4], currentTask);
    fflush(stdout);
    spinIdx++;
}

void print(const char* msg) {
    printf("%s\n", msg);
}

int run(const char* cmd) {
    spin();
    return system(cmd);
}

void taskStart(const char* name) {
    currentTask = name;
    spinIdx = 0;
    spin();
}

void taskDone() {
    printf("\r  [+] %s... done              \n", currentTask);
    fflush(stdout);
}

void createRestorePoint() {
    taskStart("creating restore point");
    run("powershell -Command \"Enable-ComputerRestore -Drive $env:SystemDrive\" >nul 2>&1");
    run("powershell -Command \"Checkpoint-Computer -Description 'Pre-WinSetupApp' -RestorePointType 'MODIFY_SETTINGS'\" >nul 2>&1");
    taskDone();
}

void regDWORD(HKEY root, const char* subKey, const char* name, DWORD val) {
    spin();
    HKEY hKey;
    if (RegCreateKeyExA(root, subKey, 0, NULL, 0, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        RegSetValueExA(hKey, name, 0, REG_DWORD, (BYTE*)&val, sizeof(DWORD));
        RegCloseKey(hKey);
    }
}

void regSZ(HKEY root, const char* subKey, const char* name, const char* val) {
    spin();
    HKEY hKey;
    if (RegCreateKeyExA(root, subKey, 0, NULL, 0, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        RegSetValueExA(hKey, name, 0, REG_SZ, (BYTE*)val, (DWORD)(strlen(val) + 1));
        RegCloseKey(hKey);
    }
}

BOOL isAdmin() {
    BOOL admin = FALSE;
    PSID grp = NULL;
    SID_IDENTIFIER_AUTHORITY auth = SECURITY_NT_AUTHORITY;
    if (AllocateAndInitializeSid(&auth, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &grp)) {
        CheckTokenMembership(NULL, grp, &admin);
        FreeSid(grp);
    }
    return admin;
}

void tweakRegistry() {
    taskStart("registry tweaks");
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Power\\PowerThrottling", "PowerThrottlingOff", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile", "NetworkThrottlingIndex", 0xFFFFFFFF);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile", "SystemResponsiveness", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile\\Tasks\\Games", "Affinity", 0);
    regSZ(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile\\Tasks\\Games", "Background Only", "False");
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile\\Tasks\\Games", "Clock Rate", 10000);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile\\Tasks\\Games", "GPU Priority", 8);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile\\Tasks\\Games", "Priority", 6);
    regSZ(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile\\Tasks\\Games", "Scheduling Category", "High");
    regSZ(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile\\Tasks\\Games", "SFIO Priority", "High");
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\ControlSet001\\Control\\Session Manager\\Memory Management\\PrefetchParameters", "EnablePrefetcher", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management\\PrefetchParameters", "EnablePrefetcher", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\WINEVT\\Channels\\Microsoft-Windows-Superfetch/Main", "Enabled", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\WINEVT\\Channels\\Microsoft-Windows-Superfetch/PfApLog", "Enabled", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\WINEVT\\Channels\\Microsoft-Windows-Superfetch/StoreLog", "Enabled", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management", "FeatureSettingsOverride", 3);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management", "FeatureSettingsOverrideMask", 3);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Power", "HibernateEnabled", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\FlyoutMenuSettings", "ShowSleepOption", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Schedule\\Maintenance", "MaintenanceDisabled", 1);
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Desktop", "MenuShowDelay", "0");
    regSZ(HKEY_CURRENT_USER, "Software\\Classes\\CLSID\\{86ca1aa0-34aa-4e8b-a509-50c905bae2a2}\\InprocServer32", NULL, "");
    regDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\BackgroundAccessApplications", "GlobalUserDisabled", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Dsh", "AllowNewsAndInterests", 0);
    regDWORD(HKEY_CURRENT_USER, "Control Panel\\Desktop", "CursorBlinkRate", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management", "ClearPageFileAtShutdown", 0);
    regDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\PushNotifications", "ToastEnabled", 0);
    regDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\VisualEffects", "VisualFXSetting", 2);
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Desktop\\WindowMetrics", "MinAnimate", "0");
    regDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "TaskbarAnimations", 0);
    regDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\DWM", "EnableAeroPeek", 0);
    regDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\DWM", "AlwaysHibernateThumbnails", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection", "AllowTelemetry", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\DataCollection", "AllowTelemetry", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\AppCompat", "AITEnable", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\AppCompat", "DisableInventory", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\AppCompat", "DisablePCA", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\AppCompat", "DisableUAR", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\SQMClient\\Windows", "CEIPEnable", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\TabletPC", "PreventHandwritingDataSharing", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\WcmSvc\\wifinetworkmanager\\config", "AutoConnectAllowedOEM", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\AdvertisingInfo", "DisabledByGroupPolicy", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\PolicyManager\\current\\device\\Bluetooth", "AllowAdvertising", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\LanmanServer\\Parameters", "IRPStackSize", 32);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\LanmanServer\\Parameters", "SizReqBuf", 17424);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "TcpAckFrequency", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "TCPNoDelay", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "TcpDelAckTicks", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "DefaultTTL", 64);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\AFD\\Parameters", "FastSendDatagramThreshold", 1500);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\AFD\\Parameters", "DefaultReceiveWindow", 65535);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\AFD\\Parameters", "DefaultSendWindow", 65535);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Image File Execution Options\\FortniteClient-Win64-Shipping.exe\\PerfOptions", "CpuPriorityClass", 3);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Image File Execution Options\\FortniteClient-Win64-Shipping.exe\\PerfOptions", "IoPriority", 3);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Image File Execution Options\\FortniteClient-Win64-Shipping.exe\\PerfOptions", "PagePriority", 5);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\PriorityControl", "Win32PrioritySeparation", 38);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Power\\PowerSettings\\54533251-82be-4824-96c1-47b60b740d00\\0cc5b647-c1df-4637-891a-dec35c318583", "Attributes", 2);
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Mouse", "MouseSpeed", "0");
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Mouse", "MouseThreshold1", "0");
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Mouse", "MouseThreshold2", "0");
    regDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\GameBar", "AllowAutoGameMode", 1);
    regDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\GameBar", "ShowStartupPanel", 0);
    regDWORD(HKEY_CURRENT_USER, "System\\GameConfigStore", "GameDVR_Enabled", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management\\PrefetchParameters", "EnableSuperfetch", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\NVIDIA Corporation\\Global\\NvTweak", "PerfBoostMode", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU", "NoAutoUpdate", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers", "HwSchMode", 2);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers", "VrrEnabled", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\nvlddmkm", "DisablePreemption", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\nvlddmkm", "DisableCudaContextPreemption", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectDraw", "EmulationOnly", 0);
    regDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\GameDVR", "AppCaptureEnabled", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "TcpTimedWaitDelay", 30);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "MaxUserPort", 65534);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "TcpMaxDataRetransmissions", 3);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "EnablePMTUDiscovery", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "EnableTCPChimney", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "EnableRSS", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\Psched", "NonBestEffortLimit", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management", "LargeSystemCache", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management", "DisablePagingExecutive", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\System", "EnableActivityFeed", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\System", "PublishUserActivities", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\System", "UploadUserActivities", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\AdvertisingInfo", "Enabled", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", "EnableTransparency", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\Windows Search", "AllowCortana", 0);
    regDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "DisallowShaking", 1);
    regDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Serialize", "StartupDelayInMSec", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile\\Tasks\\Games", "SFIO Rate", 4);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Power\\PowerSettings\\54533251-82be-4824-96c1-47b60b740d00\\0cc5b647-c1df-4637-891a-dec35c318583", "Attributes", 0);
    
    taskDone();
}

void disableServices() {
    taskStart("disable services");
    const char* svcs[] = {
        "AxInstSV", "tzautoupdate", "bthserv", "dmwappushservice", "MapsBroker",
        "lfsvc", "SharedAccess", "lltdsvc", "AppVClient", "NetTcpPortSharing",
        "CscService", "PhoneSvc", "Spooler", "PrintNotify", "QWAVE", "RmSvc",
        "RemoteAccess", "SensorDataService", "SensrSvc", "SensorService",
        "ShellHWDetection", "SCardSvr", "ScDeviceEnum", "SSDPSRV", "WiaRpc",
        "TabletInputService", "upnphost", "UserDataSvc", "UevAgentService",
        "WalletService", "FrameServer", "stisvc", "wisvc", "icssvc", "WSearch",
        "XblAuthManager", "XblGameSave", "DiagTrack", "SysMain", "WerSvc",
        "wuauserv", "DoSvc", "WbioSrvc", "WMPNetworkSvc", "XboxGipSvc",
        "XboxNetApiSvc", "Fax", "RetailDemo", "MessagingService", "OneSyncSvc",
        "BITS", "RemoteRegistry", "seclogon",
        "diagnosticshub.standardcollector.service", "WdiServiceHost", "WdiSystemHost",
        "DPS", "diagsvc"
    };
    char cmd[256];
    for (int i = 0; i < sizeof(svcs)/sizeof(svcs[0]); i++) {
        sprintf(cmd, "sc config \"%s\" start= disabled >nul 2>&1", svcs[i]);
        run(cmd);
        sprintf(cmd, "sc stop \"%s\" >nul 2>&1", svcs[i]);
        run(cmd);
    }
    taskDone();
}

void bcdTweaks() {
    taskStart("bcd tweaks");
    run("bcdedit /set hypervisorlaunchtype Off >nul 2>&1");
    run("bcdedit /set linearaddress57 OptOut >nul 2>&1");
    run("bcdedit /set firstmegabytepolicy UseAll >nul 2>&1");
    run("bcdedit /set avoidlowmemory 0x8000000 >nul 2>&1");
    run("bcdedit /set nolowmem Yes >nul 2>&1");
    run("bcdedit /set allowedinmemorysettings 0x0 >nul 2>&1");
    run("bcdedit /set isolatedcontext No >nul 2>&1");
    run("bcdedit /set vsmlaunchtype Off >nul 2>&1");
    run("bcdedit /set vm No >nul 2>&1");
    run("bcdedit /set x2apicpolicy Enable >nul 2>&1");
    run("bcdedit /set configaccesspolicy Default >nul 2>&1");
    run("bcdedit /set MSI Default >nul 2>&1");
    run("bcdedit /set usephysicaldestination No >nul 2>&1");
    run("bcdedit /set usefirmwarepcisettings No >nul 2>&1");
    run("bcdedit /set disableelamdrivers Yes >nul 2>&1");
    run("bcdedit /deletevalue useplatformclock >nul 2>&1");
    run("bcdedit /deletevalue useplatformtick >nul 2>&1");
    run("bcdedit /set tscsyncpolicy enhanced >nul 2>&1");
    run("bcdedit /set disabledynamictick yes >nul 2>&1");
    run("bcdedit /set bootdebug off >nul 2>&1");
    run("bcdedit /set debug off >nul 2>&1");
    run("bcdedit /set quietboot yes >nul 2>&1");
    run("bcdedit /set bootux disabled >nul 2>&1");
    run("bcdedit /set nx AlwaysOff >nul 2>&1");
    run("bcdedit /set nointegritychecks on >nul 2>&1");
    taskDone();
}

void powerPlan() {
    taskStart("power plan");
    run("powercfg -duplicatescheme e9a42b02-d5df-448d-aa00-03f14749eb61 99999999-9999-9999-9999-999999999999 >nul 2>&1");
    run("powercfg -setactive 99999999-9999-9999-9999-999999999999 >nul 2>&1");
    run("powercfg /change standby-timeout-ac 0 >nul 2>&1");
    run("powercfg /change standby-timeout-dc 0 >nul 2>&1");
    run("powercfg /change monitor-timeout-ac 0 >nul 2>&1");
    run("powercfg /change hibernate-timeout-ac 0 >nul 2>&1");
    run("powercfg -setacvalueindex SCHEME_CURRENT SUB_USB USBSELECTIVESUSPEND 0 >nul 2>&1");
    run("powercfg -setactive SCHEME_CURRENT >nul 2>&1");
    run("powercfg -h off >nul 2>&1");
    taskDone();
}

void disableNetworkPowerSaving() {
    taskStart("network adapter optimization");
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters\\Interfaces", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        char subkeyName[256];
        DWORD index = 0;
        DWORD nameLen;
        while (1) {
            nameLen = sizeof(subkeyName);
            if (RegEnumKeyExA(hKey, index++, subkeyName, &nameLen, NULL, NULL, NULL, NULL) != ERROR_SUCCESS)
                break;
            char fullPath[512];
            sprintf(fullPath, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters\\Interfaces\\%s", subkeyName);
            regDWORD(HKEY_LOCAL_MACHINE, fullPath, "TcpAckFrequency", 1);
            regDWORD(HKEY_LOCAL_MACHINE, fullPath, "TCPNoDelay", 1);
            regDWORD(HKEY_LOCAL_MACHINE, fullPath, "TcpWindowSize", 65535);
        }
        RegCloseKey(hKey);
    }
    taskDone();
}

void optimizeStorage() {
    taskStart("storage optimization");
    run("fsutil behavior set DisableDeleteNotify 0 >nul 2>&1");
    run("fsutil behavior set disablelastaccess 1 >nul 2>&1");
    run("fsutil behavior set disable8dot3 1 >nul 2>&1");
    run("fsutil behavior set disablecompression 1 >nul 2>&1");
    run("powershell -Command \"Disable-MMAgent -MemoryCompression\" >nul 2>&1");
    taskDone();
}

void visualTweaks() {
    taskStart("visual tweaks");
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "ListviewShadow", 0);
    regDWORD(HKEY_CURRENT_USER, "Control Panel\\Desktop", "SmoothScroll", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "TaskbarSmallIcons", 1);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "ExtendedUIHoverTime", 30000);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", "AppsUseLightTheme", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", "SystemUsesLightTheme", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "TaskbarMn", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Search", "SearchboxTaskbarMode", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "TaskbarDa", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Policies\\Microsoft\\Windows\\Explorer", "DisableNotificationCenter", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\Personalization", "NoLockScreen", 1);
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Desktop", "ScreenSaveActive", "0");
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "SnapAssist", 0);
    regDWORD(HKEY_CURRENT_USER, "Control Panel\\Desktop", "MouseWheelRouting", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\System", "AllowClipboardHistory", 0);
    taskDone();
}

void gpuTweaks() {
    taskStart("gpu tweaks");
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers\\Scheduler", "EnablePreemption", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\0000", "RMHdcpKeyglobZero", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\0000", "ThreadPriority", 31);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\Dwm", "OverlayTestMode", 5);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\Dwm", "ForceEffectMode", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\0000", "PerfLevelSrc", 0x2222);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\0000", "PowerMizerEnable", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\0000", "PowerMizerLevel", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\0000", "DisableDynamicPstate", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\NVIDIA Corporation\\NvControlPanel2\\Client", "OptInOrOutPreference", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers", "TdrDelay", 60);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers", "TdrDdiDelay", 60);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers", "TdrLevel", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers", "EnableShaderCache", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers", "DisableVRR", 1);
    run("schtasks /Change /TN \"NvTmMon_{B2FE1952-0186-46C3-BAEC-A80AA35AC5B8}\" /Disable >nul 2>&1");
    run("schtasks /Change /TN \"NvTmRep_{B2FE1952-0186-46C3-BAEC-A80AA35AC5B8}\" /Disable >nul 2>&1");
    taskDone();
}

void cpuTweaks() {
    taskStart("cpu tweaks");
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Processor", "Capabilities", 0x0007e066);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\PriorityControl", "IRQ8Priority", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\PriorityControl", "IRQ0Priority", 2);
    run("powercfg -setacvalueindex scheme_current sub_processor CPMINCORES 50 >nul 2>&1");
    run("powercfg -setacvalueindex scheme_current sub_processor PROCTHROTTLEMIN 50 >nul 2>&1");
    run("powercfg -setacvalueindex scheme_current sub_processor PROCTHROTTLEMAX 100 >nul 2>&1");
    run("powercfg -setacvalueindex scheme_current sub_processor IDLEDISABLE 0 >nul 2>&1");
    run("powercfg -setacvalueindex scheme_current sub_processor PERFBOOSTMODE 2 >nul 2>&1");
    run("powercfg -setacvalueindex scheme_current SUB_PCIEXPRESS ASPM 0 >nul 2>&1");
    run("powercfg -setactive scheme_current >nul 2>&1");
    taskDone();
}
void usbTweaks() {
    taskStart("usb tweaks");
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\USB", "DisableSelectiveSuspend", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Class\\{745a17a0-74d3-11d0-b6fe-00a0c90f57da}", "IdleInWorkingState", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\usbohci\\Parameters", "LegacySupport", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\usbhub\\Parameters", "DeviceRemovalPolicy", 3);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Enum\\USB", "EnhancedPowerManagementEnabled", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\USB", "ForceUSB3", 1);
    run("powercfg -setacvalueindex scheme_current 2a737441-1930-4402-8d77-b2bebba308a3 48e6b7a6-50f5-4782-a5d4-53bb8f07e226 0 >nul 2>&1");
    run("powercfg -setactive scheme_current >nul 2>&1");
    taskDone();
}

void ramTweaks() {
    taskStart("ram tweaks");
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management", "IoPageLockLimit", 134217728);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management", "DisablePageCombining", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management", "NonPagedPoolSize", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management", "SystemCacheDirtyPageThreshold", 0);
    run("wmic computersystem set AutomaticManagedPagefile=False >nul 2>&1");
    taskDone();
}

void cleanTemp() {
    taskStart("temp cleanup");
    char path[MAX_PATH], cmd[512];
    GetTempPathA(MAX_PATH, path);
    sprintf(cmd, "del /s /f /q \"%s*.*\" >nul 2>&1", path);
    run(cmd);
    GetWindowsDirectoryA(path, MAX_PATH);
    sprintf(cmd, "del /s /f /q \"%s\\Temp\\*.*\" >nul 2>&1", path);
    run(cmd);
    sprintf(cmd, "del /s /f /q \"%s\\Prefetch\\*.*\" >nul 2>&1", path);
    run(cmd);
    run("for /F \"tokens=*\" %G in ('wevtutil.exe el') DO wevtutil.exe cl \"%G\" >nul 2>&1");
    run("ipconfig /flushdns >nul 2>&1");
    taskDone();
}

void disableTasks() {
    taskStart("scheduled tasks");
    run("schtasks /Change /TN \"Microsoft\\Windows\\Application Experience\\Microsoft Compatibility Appraiser\" /Disable >nul 2>&1");
    run("schtasks /Change /TN \"Microsoft\\Windows\\Application Experience\\ProgramDataUpdater\" /Disable >nul 2>&1");
    run("schtasks /Change /TN \"Microsoft\\Windows\\Autochk\\Proxy\" /Disable >nul 2>&1");
    run("schtasks /Change /TN \"Microsoft\\Windows\\Customer Experience Improvement Program\\Consolidator\" /Disable >nul 2>&1");
    run("schtasks /Change /TN \"Microsoft\\Windows\\Customer Experience Improvement Program\\UsbCeip\" /Disable >nul 2>&1");
    run("schtasks /Change /TN \"Microsoft\\Windows\\DiskDiagnostic\\Microsoft-Windows-DiskDiagnosticDataCollector\" /Disable >nul 2>&1");
    taskDone();
}

void networkTweaks() {
    taskStart("network optimization");
    run("netsh int tcp set global autotuninglevel=normal >nul 2>&1");
    run("netsh int tcp set global chimney=disabled >nul 2>&1");
    run("netsh int tcp set global dca=disabled >nul 2>&1");
    run("netsh int tcp set global netdma=disabled >nul 2>&1");
    run("netsh int tcp set global ecncapability=disabled >nul 2>&1");
    run("netsh int tcp set global timestamps=disabled >nul 2>&1");
    run("netsh int tcp set global rss=enabled >nul 2>&1");
    run("netsh int tcp set global congestionprovider=ctcp >nul 2>&1");
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip6\\Parameters", "DisabledComponents", 0x20);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "DisableIPSourceRouting", 2);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\AdvertisingInfo", "Enabled", 0);
    taskDone();
}

void directxTweaks() {
    taskStart("directx tweaks");
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "DisableVidMemVBs", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "FlipNoVsync", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "EnableDebugLayer", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectX", "DisableErrorReporting", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectX", "ForceD3D12", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectX", "MaxFrameLatency", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectX", "Telemetry", 0);
    taskDone();
}

void fullscreenTweaks() {
    taskStart("fullscreen tweaks");
    regDWORD(HKEY_CURRENT_USER, "System\\GameConfigStore", "GameDVR_DXGIHonorFSEWindowsCompatible", 1);
    regDWORD(HKEY_CURRENT_USER, "System\\GameConfigStore", "GameDVR_FSEBehavior", 2);
    regDWORD(HKEY_CURRENT_USER, "System\\GameConfigStore", "GameDVR_FSEBehaviorMode", 2);
    regDWORD(HKEY_CURRENT_USER, "System\\GameConfigStore", "GameDVR_HonorUserFSEBehaviorMode", 1);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\GameBar", "AllowAutoGameMode", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\GameBar", "AutoGameModeEnabled", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\GameBar", "UseNexusForGameBarEnabled", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Notifications\\Settings", "NOC_GLOBAL_SETTING_TOASTS_ENABLED", 0);
    taskDone();
}

void debloatApps() {
    taskStart("debloat apps");
    const char* apps[] = {
        "xbox", "skype", "cortana", "windowscommunicationsapps", "maps",
        "bingweather", "people", "zunemusic", "zunevideo", "3dviewer",
        "mixedreality", "feedback", "gethelp", "getstarted", "solitaire",
        "stickynotes", "yourphone", "clipchamp"
    };
    char cmd[512];
    for (int i = 0; i < sizeof(apps)/sizeof(apps[0]); i++) {
        sprintf(cmd, "powershell -Command \"Get-AppxPackage *%s* | Remove-AppxPackage\" >nul 2>&1", apps[i]);
        run(cmd);
    }
    run("taskkill /f /im OneDrive.exe >nul 2>&1");
    run("\"%SystemRoot%\\SysWOW64\\OneDriveSetup.exe\" /uninstall >nul 2>&1");
    run("\"%SystemRoot%\\System32\\OneDriveSetup.exe\" /uninstall >nul 2>&1");
    taskDone();
}

void additionalTweaks() {
    taskStart("additional tweaks");
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows Defender", "DisableAntiSpyware", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows Defender\\Real-Time Protection", "DisableRealtimeMonitoring", 1);
    run("netsh advfirewall set allprofiles state off >nul 2>&1");
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System", "EnableLUA", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Remote Assistance", "fAllowToGetHelp", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Terminal Server", "fDenyTSConnections", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\System", "EnableCdp", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\DeliveryOptimization", "DODownloadMode", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\AppCompat", "DisableEngine", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\PreviewBuilds", "AllowBuildPreview", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\FileSystem", "LongPathsEnabled", 1);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Policies\\Microsoft\\Windows\\Explorer", "DisableSearchBoxSuggestions", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\NetworkProvider", "MaxProviderDelay", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\Windows Error Reporting", "Disabled", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\System", "EnableSmartScreen", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\FTH", "Enabled", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Office\\Common\\ClientTelemetry", "DisableTelemetry", 1);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Siuf\\Rules", "NumberOfSIUFInPeriod", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection", "DoNotShowFeedbackNotifications", 1);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", "SilentInstalledAppsEnabled", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", "SystemPaneSuggestionsEnabled", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", "SoftLandingEnabled", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", "SubscribedContent-338389Enabled", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", "SubscribedContent-310093Enabled", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", "SubscribedContent-338388Enabled", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", "SubscribedContent-338393Enabled", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", "SubscribedContent-353694Enabled", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", "SubscribedContent-353696Enabled", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", "PreInstalledAppsEnabled", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", "PreInstalledAppsEverEnabled", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\CloudContent", "DisableWindowsConsumerFeatures", 1);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "ShowSyncProviderNotifications", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Search", "BingSearchEnabled", 0);
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Desktop", "AutoEndTasks", "1");
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Desktop", "WaitToKillAppTimeout", "2000");
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Desktop", "HungAppTimeout", "1000");
    regSZ(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control", "WaitToKillServiceTimeout", "2000");
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "LaunchTo", 1);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "HideFileExt", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "Hidden", 1);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "ShowSuperHidden", 1);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "Start_TrackProgs", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "Start_TrackDocs", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\SettingSync", "SyncPolicy", 5);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\CrashControl", "LogEvent", 1);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\CapabilityAccessManager\\ConsentStore\\location", "Value", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", "ConfirmFileDelete", 0);
    regDWORD(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\StorageSense\\Parameters\\StoragePolicy", "01", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Dsh", "AllowNewsAndInterests", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\mouclass\\Parameters", "MouseDataQueueSize", 100);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\kbdclass\\Parameters", "KeyboardDataQueueSize", 100);
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Mouse", "MouseSensitivity", "10");
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Accessibility\\StickyKeys", "Flags", "506");
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Accessibility\\Keyboard Response", "Flags", "122");
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Accessibility\\ToggleKeys", "Flags", "58");
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Keyboard", "KeyboardSpeed", "31");
    regSZ(HKEY_CURRENT_USER, "Control Panel\\Keyboard", "KeyboardDelay", "0");
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile", "NoLazyMode", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile", "AlwaysOn", 0);
    run("schtasks /Change /TN \"\\Microsoft\\Windows\\Defrag\\ScheduledDefrag\" /Disable >nul 2>&1");
    taskDone();
}

void extendedCpuTweaks() {
    taskStart("extended cpu tweaks");
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\ControlSet001\\Control\\Class{4d36e968-e325-11ce-bfc1-08002be10318}\\0000", "PerfTargetEnable", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\ControlSet001\\Control\\Class{4d36e968-e325-11ce-bfc1-08002be10318}\\0000", "RmEnableBoostClock", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\ControlSet001\\Control\\Class{4d36e968-e325-11ce-bfc1-08002be10318}\\0000", "EnableAggressivePStateBoost", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Processor\\Power\\PerfBoostMode", "Enable", 2);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control", "ThreadBoostType", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control", "ThreadSchedulingModel", 2);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\kernel", "PerfIsoEnabled", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Processor", "DisableAsserts", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Quota System", "EnableCpuQuota", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Kernel", "DisableTsx", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\ControlSet001\\Control\\Session Manager\\kernel", "DisableTsx", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Power\\EnergyEstimation\\TaggedEnergy", "DisableTaggedEnergyLogging", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Power\\EnergyEstimation\\TaggedEnergy", "TelemetryMaxApplication", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Power\\EnergyEstimation\\TaggedEnergy", "TelemetryMaxTagPerApplication", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\DWM", "EnableCpuClipping", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Processor\\Power\\HTScheduling", "Enable", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\NUMA", "SplitLargeNodes", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\ControlSet001\\Control\\Session Manager\\Memory Management", "IoPageLockLimit", 0x7a1200);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\ControlSet001\\Control\\Session Manager\\Memory Management", "FeatureSettings", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\ControlSet001\\Control\\Session Manager\\Memory Management", "EnableCfg", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management", "EnableCfg", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management", "MoveImages", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Kernel", "DisableExceptionChainValidation", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager", "ProtectionMode", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\kernel", "DistributeTimers", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Power", "CoalescingTimerInterval", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management", "CoalescingTimerInterval", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\kernel", "CoalescingTimerInterval", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Executive", "CoalescingTimerInterval", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Session Manager", "CoalescingTimerInterval", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Power\\ModernSleep", "CoalescingTimerInterval", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Power", "CoalescingTimerInterval", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control", "CoalescingTimerInterval", 0);
    taskDone();
}

void extendedDirectXTweaks() {
    taskStart("extended directx tweaks");
    regDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\DirectX\\GraphicsSettings", "SwapEffectUpgradeCache", 1);
    regDWORD(HKEY_CURRENT_USER, "Software\\Microsoft\\DirectX\\GraphicsSettings", "SpecificGPUOptionApplicable", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\DXGKrnl", "MonitorLatencyTolerance", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\DXGKrnl", "MonitorRefreshLatencyTolerance", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "DisableDP2", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\Direct3D", "DisableDP2", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "D3DXDoNotMute", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\Direct3D", "D3DXDoNotMute", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectDraw", "DisableDDSCAPSInDDSD", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\DirectDraw", "DisableDDSCAPSInDDSD", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\DirectDraw", "EmulationOnly", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectMusic", "DisableHWAcceleration", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\DirectMusic", "DisableHWAcceleration", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectDraw", "EmulatePointSprites", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\DirectDraw", "EmulatePointSprites", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D\\Drivers", "ForceRgbRasterizer", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\Direct3D\\Drivers", "ForceRgbRasterizer", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectDraw", "EmulateStateBlocks", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\DirectDraw", "EmulateStateBlocks", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectDraw", "DisableMMX", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\DirectDraw", "DisableMMX", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "DisableMMX", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\Direct3D", "DisableMMX", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "MMXFastPath", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\Direct3D", "MMXFastPath", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "UseMMXForRGB", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\Direct3D", "UseMMXForRGB", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D\\Drivers", "UseMMXForRGB", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\Direct3D\\Drivers", "UseMMXForRGB", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D\\Drivers", "EnumSeparateMMX", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\Direct3D\\Drivers", "EnumSeparateMMX", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\Direct3D", "FlipNoVsync", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "EnableDebugging", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "FullDebug", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "DisableDM", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "EnableMultimonDebugging", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "LoadDebugRuntime", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectDraw", "ForceNoSysLock", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\DirectDraw", "ForceNoSysLock", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectDraw", "ModeXOnly", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\DirectDraw", "ModeXOnly", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectDraw", "DisableAGPSupport", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\DirectDraw", "DisableAGPSupport", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectDraw", "UseNonLocalVidMem", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\DirectDraw", "UseNonLocalVidMem", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "UseNonLocalVidMem", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\Direct3D", "UseNonLocalVidMem", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectDraw", "EnablePrintScreen", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\DirectDraw", "EnablePrintScreen", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DirectDraw", "VGABuffer", 21181233);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\DirectDraw", "VGABuffer", 21181233);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "VGABuffer", 21181233);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\Direct3D", "VGABuffer", 21181233);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Direct3D", "FewVertices", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Wow6432Node\\Microsoft\\Direct3D", "FewVertices", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\ControlSet001\\Control\\Class{4d36e968-e325-11ce-bfc1-08002be10318}\\0000", "EnableShaderCache", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\ControlSet001\\Control\\Class{4d36e968-e325-11ce-bfc1-08002be10318}\\0000", "EnableVirtualTopologySupport", 1);
    regDWORD(HKEY_CURRENT_USER, "Software\\DirectX", "PerformanceMode", 1);
    regDWORD(HKEY_CURRENT_USER, "Software\\DirectX", "GameMode", 1);
    taskDone();
}

void extendedDiskTweaks() {
    taskStart("extended disk tweaks");
    run("reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Services\\stornvme\\Parameters\\Device\" /v MaxIORequests /t REG_DWORD /d 64 /f >nul 2>&1");
    run("reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Services\\nvme064\\Parameters\\Device\" /v MaxIORequests /t REG_DWORD /d 64 /f >nul 2>&1");
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        char sub[256];
        DWORD idx = 0;
        DWORD len;
        while (1) {
            len = sizeof(sub);
            if (RegEnumKeyExA(hKey, idx++, sub, &len, NULL, NULL, NULL, NULL) != ERROR_SUCCESS)
                break;
            char path[512];
            HKEY hSub;
            sprintf(path, "SYSTEM\\CurrentControlSet\\Services\\%s", sub);
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, path, 0, KEY_READ, &hSub) == ERROR_SUCCESS) {
                DWORD val;
                DWORD sz = sizeof(DWORD);
                if (RegQueryValueExA(hSub, "EnableHIPM", NULL, NULL, (BYTE*)&val, &sz) == ERROR_SUCCESS) {
                    regDWORD(HKEY_LOCAL_MACHINE, path, "EnableHIPM", 0);
                    regDWORD(HKEY_LOCAL_MACHINE, path, "EnableDIPM", 0);
                    regDWORD(HKEY_LOCAL_MACHINE, path, "EnableHDDParking", 0);
                }
                RegCloseKey(hSub);
            }
        }
        RegCloseKey(hKey);
    }
    taskDone();
}

void extendedMouseTweaks() {
    taskStart("extended mouse tweaks");
    run("reg add \"HKU\\.DEFAULT\\Control Panel\\Mouse\" /v MouseSpeed /t REG_SZ /d 0 /f >nul 2>&1");
    run("reg add \"HKU\\.DEFAULT\\Control Panel\\Mouse\" /v MouseThreshold1 /t REG_SZ /d 0 /f >nul 2>&1");
    run("reg add \"HKU\\.DEFAULT\\Control Panel\\Mouse\" /v MouseThreshold2 /t REG_SZ /d 0 /f >nul 2>&1");
    run("reg add \"HKCU\\Control Panel\\Mouse\" /v SmoothMouseXCurve /t REG_BINARY /d 0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000 /f >nul 2>&1");
    run("reg add \"HKCU\\Control Panel\\Mouse\" /v SmoothMouseYCurve /t REG_BINARY /d 0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000 /f >nul 2>&1");
    taskDone();
}

void gamePriorityTweaks() {
    taskStart("game priority tweaks");
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Image File Execution Options\\csgo.exe\\PerfOptions", "CpuPriorityClass", 3);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Image File Execution Options\\csgo.exe\\PerfOptions", "IoPriority", 3);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Image File Execution Options\\csgo.exe\\PerfOptions", "PagePriority", 5);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Image File Execution Options\\cod.exe\\PerfOptions", "CpuPriorityClass", 3);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Image File Execution Options\\cod.exe\\PerfOptions", "IoPriority", 3);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Image File Execution Options\\cod.exe\\PerfOptions", "PagePriority", 5);
    taskDone();
}

void extendedGpuTweaks() {
    taskStart("extended gpu tweaks");
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers", "RmGpsPsEnablePerCpuCoreDpc", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers\\Power", "RmGpsPsEnablePerCpuCoreDpc", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\nvlddmkm", "RmGpsPsEnablePerCpuCoreDpc", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\nvlddmkm\\NVAPI", "RmGpsPsEnablePerCpuCoreDpc", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\nvlddmkm\\Global\\NVTweak", "RmGpsPsEnablePerCpuCoreDpc", 1);
    taskDone();
}

void extendedNetworkTweaks() {
    taskStart("extended network tweaks");
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Dnscache\\Parameters", "NegativeCacheTime", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Dnscache\\Parameters", "NetFailureCacheTime", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Dnscache\\Parameters", "NegativeSOACacheTime", 0);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "ForwardBufferMemory", 0x24a00);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "NumForwardPackets", 0x24a);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "MaxForwardBufferMemory", 0x24a00);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "MaxNumForwardPackets", 0x24a);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters", "MaxFreeTcbs", 65536);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\ServiceProvider", "LocalPriority", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\ServiceProvider", "NetbtPriority", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\ServiceProvider", "HostsPriority", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\ServiceProvider", "DnsPriority", 1);
    regDWORD(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\MSMQ\\Parameters", "TCPNoDelay", 1);
    taskDone();
}

int main() {
    char conhost[MAX_PATH];
    GetSystemDirectoryA(conhost, MAX_PATH);
    strcat(conhost, "\\conhost.exe");
    HWND cw = GetConsoleWindow();
    if (cw) {
        char title[256];
        GetWindowTextA(cw, title, sizeof(title));
        if (strstr(title, "WindowsTerminal") || strstr(title, "wt.exe")) {
            char self[MAX_PATH];
            GetModuleFileNameA(NULL, self, MAX_PATH);
            char cmd[512];
            sprintf(cmd, "%s %s", conhost, self);
            STARTUPINFOA si = {sizeof(si)};
            PROCESS_INFORMATION pi;
            if (CreateProcessA(NULL, cmd, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
                return 0;
            }
        }
    }
    SetConsoleTitleA("windows setup app");
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    GetConsoleMode(hOut, &mode);
    SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    if (!isAdmin()) {
        print("error: run as administrator");
        print("press enter to exit...");
        getchar();
        return 1;
    }
    print("windows setup app");
    print("");
    createRestorePoint();
    tweakRegistry();
    disableServices();
    bcdTweaks();
    powerPlan();
    cleanTemp();
    disableTasks();
    networkTweaks();
    disableNetworkPowerSaving();
    optimizeStorage();
    visualTweaks();
    gpuTweaks();
    cpuTweaks();
    usbTweaks();
    ramTweaks();
    directxTweaks();
    fullscreenTweaks();
    debloatApps();
    additionalTweaks();
    extendedCpuTweaks();
    extendedDirectXTweaks();
    extendedDiskTweaks();
    extendedMouseTweaks();
    gamePriorityTweaks();
    extendedGpuTweaks();
    extendedNetworkTweaks();
    print("");
    print("all tweaks applied. restart your computer.");
    print("press enter to exit...");
    getchar();
    return 0;
}
