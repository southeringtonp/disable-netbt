#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <wchar.h>
#include <winreg.h>
#include <winstring.h>

#define BASE_KEY L"SYSTEM\\CurrentControlSet\\Services\\NetBT\\Parameters\\Interfaces"
#define EXPECTED_VALUE 2            // 2 = Netbios Disabled
#define MAX_KEY_LENGTH  255
#define MAX_PATH_LENGTH 2048



int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {

    LSTATUS z;                        // Throwaway return code
    int zz;                                 // Throwaway integer return code
    HKEY hBaseKey = NULL;                          // Interfaces key
    HKEY hSubKey = NULL;                           // Tcpip_{GUID} subkey
    DWORD cSubkeys = 0;                     // Number of subkeys
    DWORD cbMaxSubKey = 0;                  // Longest subkey size
    WCHAR subkeyName[MAX_KEY_LENGTH];       // buffer for subkey name
    WCHAR subKeyPath[MAX_PATH_LENGTH];      // buffer to full subkey path
    DWORD bufSize = 0;                      // size of name buffer
    DWORD data = 0;                         // data value for get/set operations
    DWORD dataSize = sizeof(data);          // data size for get/set operations

    // Open the base Interfaces key
    z = RegOpenKeyExW(HKEY_LOCAL_MACHINE, BASE_KEY, 0, KEY_READ, &hBaseKey);
    if (z != ERROR_SUCCESS) return 1;

    // Query the list of subkeys (should be one per adapter)
    z = RegQueryInfoKeyW(
        hBaseKey, NULL, NULL, NULL, &cSubkeys, &cbMaxSubKey, 
        NULL, NULL, NULL, NULL, NULL, NULL
    );
    if (z != ERROR_SUCCESS) {
        RegCloseKey(hBaseKey);
        return 2;
    }

    // Loop through each Tcpip interface
    if (cSubkeys) {
        for (DWORD i = 0; i < cSubkeys; i++) {

            bufSize = MAX_KEY_LENGTH;
            z = RegEnumKeyExW(hBaseKey, i, subkeyName, &bufSize, NULL, NULL, NULL, NULL);
            if (z == ERROR_SUCCESS)
            {
                // Ignore any extra subkeys
                zz = wcsncmp(subkeyName, L"Tcpip_{", 7);
                if (zz) continue;

                // Generate the full path to the key
                snwprintf(subKeyPath, MAX_PATH_LENGTH, L"%ls\\%ls", BASE_KEY, subkeyName);

                // Open the subkey
                z = RegOpenKeyExW(HKEY_LOCAL_MACHINE, subKeyPath, 0, KEY_READ | KEY_SET_VALUE, &hSubKey);
                if (z != ERROR_SUCCESS) continue;

                // Read the value of NetbiosOptions
                // Ignore errors and default to zero
                dataSize = sizeof(data);
                z = RegGetValueW(
                    HKEY_LOCAL_MACHINE, subKeyPath, L"NetbiosOptions",
                    RRF_RT_DWORD, NULL, &data, &dataSize
                );
                if (z != ERROR_SUCCESS) data = 0;

                // Disable NetBIOS in the registry, only if needed
                if (data != EXPECTED_VALUE) {
                    data = EXPECTED_VALUE;
                    dataSize = sizeof(data);
                    zz = RegSetValueExW(
                        hSubKey, L"NetbiosOptions", 0,
                        REG_DWORD, (const BYTE *)&data, dataSize
                    );
                    if (zz != ERROR_SUCCESS) {
                        RegCloseKey(hSubKey);
                        continue;
                    }
                }
                RegCloseKey(hSubKey);
            }
        }
    }
    RegCloseKey(hBaseKey);
    return 0;
}
