#define UNICODE
#define _UNICODE
#include <windows.h>
#include <wchar.h>
#include <winreg.h>

#define BASE_KEY L"SYSTEM\\CurrentControlSet\\Services\\NetBT\\Parameters\\Interfaces"
#define EXPECTED_VALUE 2            // 2 = Netbios Disabled
#define MAX_KEY_LENGTH  255



int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {

    int cmp;                                // Throwaway status for string comparison
    LSTATUS z;                              // Throwaway return code
    LSTATUS zz;                             // Throwaway integer return code
    HKEY hBaseKey = NULL;                   // Interfaces key
    HKEY hSubKey = NULL;                    // Tcpip_{GUID} subkey
    DWORD cSubkeys = 0;                     // Number of subkeys
    WCHAR subkeyName[MAX_KEY_LENGTH+1];     // buffer for subkey name plus null terminator
    DWORD bufSize = 0;                      // size of name buffer
    DWORD data = 0;                         // data value for get/set operations
    DWORD dataSize = sizeof(data);          // data size for get/set operations
    DWORD dataType = 0;                     // data type returned

    // Open the base Interfaces key
    z = RegOpenKeyExW(HKEY_LOCAL_MACHINE, BASE_KEY, 0, KEY_READ, &hBaseKey);
    if (z != ERROR_SUCCESS) return 1;

    // Query the list of subkeys (should be one per adapter)
    z = RegQueryInfoKeyW(
        hBaseKey, NULL, NULL, NULL, &cSubkeys, NULL,
        NULL, NULL, NULL, NULL, NULL, NULL
    );
    if (z != ERROR_SUCCESS) {
        RegCloseKey(hBaseKey);
        return 2;
    }

    // Loop through each Tcpip interface
    // This could be stale if actively changing, but sufficiently unlikely that we don't care.
    if (cSubkeys) {
        for (DWORD i = 0; i < cSubkeys; i++) {
            bufSize = MAX_KEY_LENGTH + 1;
            z = RegEnumKeyExW(hBaseKey, i, subkeyName, &bufSize, NULL, NULL, NULL, NULL);
            if (z == ERROR_MORE_DATA) {
                // We don't care about subkeys that aren't named TcpIp_{guid}, so just skip anything with a long name.
                continue;
            }
            if (z == ERROR_SUCCESS) {
                // Ignore any extra/invalid subkeys. Valid subkey names will always be 44 characters...
                cmp = _wcsnicmp(subkeyName, L"Tcpip_{", 7);
                if (cmp) continue;

                // Open the subkey
                z = RegOpenKeyExW(hBaseKey, subkeyName, 0, KEY_READ | KEY_SET_VALUE, &hSubKey);
                if (z != ERROR_SUCCESS) continue;

                // Read the value of NetbiosOptions.  Ignore errors and default to zero.
                dataType = 0;
                dataSize = sizeof(data);
                z = RegQueryValueExW(hSubKey, L"NetbiosOptions", NULL, &dataType, (LPBYTE)&data, &dataSize);
                if (z != ERROR_SUCCESS || dataType != REG_DWORD) data = 0;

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
