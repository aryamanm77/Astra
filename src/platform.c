#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
const unsigned char *embedded_font(int *length) {
    HRSRC resource = FindResourceW(NULL, MAKEINTRESOURCEW(101), MAKEINTRESOURCEW(10));
    HGLOBAL data = resource ? LoadResource(NULL, resource) : NULL;
    *length = resource ? (int)SizeofResource(NULL, resource) : 0;
    return data ? LockResource(data) : NULL;
}
void missing_assets_warning(void) {
    MessageBoxW(NULL, L"ASTRA's visual assets are missing. Download and extract the complete ASTRA-Windows-x64.zip release, then run ASTRA.exe inside the extracted ASTRA folder.", L"ASTRA - missing visual assets", MB_OK | MB_ICONWARNING);
}
#else
const unsigned char *embedded_font(int *length) { *length = 0; return 0; }
void missing_assets_warning(void) {}
#endif
