#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
static const struct { const char *path; int id; } resources[] = {
#include "embedded_map.inc"
};
const unsigned char *embedded_asset(const char *path, int *length) {
    *length = 0;
    if (!strcmp(path,"assets/plex.ttf")) {
        HRSRC res=FindResourceW(NULL,MAKEINTRESOURCEW(101),MAKEINTRESOURCEW(10));
        HGLOBAL data=res ? LoadResource(NULL,res) : NULL;
        *length=res ? (int)SizeofResource(NULL,res) : 0;
        return data ? LockResource(data) : NULL;
    }
    for (unsigned i=0; i<sizeof resources/sizeof resources[0]; ++i) {
        if (strcmp(path,resources[i].path)) continue;
        HRSRC res=FindResourceW(NULL,MAKEINTRESOURCEW(resources[i].id),MAKEINTRESOURCEW(10));
        HGLOBAL data=res ? LoadResource(NULL,res) : NULL;
        *length=res ? (int)SizeofResource(NULL,res) : 0;
        return data ? LockResource(data) : NULL;
    }
    return NULL;
}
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
const unsigned char *embedded_asset(const char *path, int *length) { (void)path; *length=0; return 0; }
const unsigned char *embedded_font(int *length) { *length = 0; return 0; }
void missing_assets_warning(void) {}
#endif
