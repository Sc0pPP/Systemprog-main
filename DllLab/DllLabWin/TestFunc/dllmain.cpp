#include <windows.h>
#include <cstdio>

/* Глобальные данные библиотеки: у каждого процесса своя копия */
int g_loadCount = 0;

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    switch (reason)
    {
    case DLL_PROCESS_ATTACH:
        /* не посылать DLL_THREAD_ATTACH/DLL_THREAD_DETACH — экономим вызовы */
        DisableThreadLibraryCalls(hModule);
        g_loadCount++;
        printf("[DllMain] библиотека загружена (загрузок за сеанс: %d)\n", g_loadCount);
        break;
    case DLL_PROCESS_DETACH:
        printf("[DllMain] библиотека выгружена\n");
        break;
    }
    return TRUE;
}
