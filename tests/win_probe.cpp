// Prints the size of the live system pointers, as any other program sees them.
#include <windows.h>
#include <stdio.h>
#include <initializer_list>
int main() { SetProcessDPIAware(); for (int id : {32512, 32649, 32514, 32513, 32651, 32631, 32671, 32672}) { HCURSOR c = LoadCursorW(nullptr, MAKEINTRESOURCEW(id)); ICONINFO i{}; BITMAP b{}; if (c && GetIconInfo(c, &i)) { GetObjectW(i.hbmColor ? i.hbmColor : i.hbmMask, sizeof b, &b); printf("%d:%ldx%ld@%lu,%lu ", id, b.bmWidth, b.bmHeight, i.xHotspot, i.yHotspot); } else printf("%d:none ", id); } puts(""); }
