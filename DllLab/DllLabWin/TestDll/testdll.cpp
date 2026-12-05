#include <windows.h>
#include <cstdio>
#include <cstring>

/* Указатели на функции библиотеки (для явной загрузки) */
typedef void               (*HelloFunc)();
typedef int                (*BinaryOpFunc)(int, int);
typedef double             (*DivFunc)(int, int);
typedef unsigned long long (*FactFunc)(int);
typedef void               (*ReverseFunc)(char*);
typedef int                (*IntFunc)();

/* Путь к TestFunc.dll рядом с собственным exe-файлом */
static void dllPath(char* out, size_t size, const char* name)
{
    GetModuleFileNameA(NULL, out, (DWORD)size);
    char* slash = strrchr(out, '\\');
    if (!slash)
        slash = strrchr(out, '/');
    if (slash)
        slash[1] = '\0';
    else
        out[0] = '\0';
    strncat(out, name, size - strlen(out) - 1);
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);

    char lib[MAX_PATH], missing[MAX_PATH];
    dllPath(lib, sizeof(lib), "TestFunc.dll");
    dllPath(missing, sizeof(missing), "Missing.dll");

    printf("=== Явная (run-time) загрузка DLL ===\n");

    /* --- Тест 1: загрузка и вызов Hello --- */
    printf("\n--- Тест 1: LoadLibrary + вызов Hello ---\n");
    HMODULE h = LoadLibraryA(lib);
    if (!h)
    {
        printf("Ошибка: не найден файл библиотеки (код %lu)\n", GetLastError());
        return 1;
    }
    HelloFunc hello = (HelloFunc)GetProcAddress(h, "Hello");
    if (hello)
        hello();
    else
        printf("Ошибка: в библиотеке нет функции Hello\n");

    /* --- Тест 2: функции с параметрами и возвращаемым значением --- */
    printf("\n--- Тест 2: математические функции ---\n");
    BinaryOpFunc add = (BinaryOpFunc)GetProcAddress(h, "Add");
    BinaryOpFunc sub = (BinaryOpFunc)GetProcAddress(h, "Sub");
    BinaryOpFunc mul = (BinaryOpFunc)GetProcAddress(h, "Mul");
    BinaryOpFunc gcd = (BinaryOpFunc)GetProcAddress(h, "GCD");
    DivFunc      div = (DivFunc)GetProcAddress(h, "Div");
    FactFunc    fact = (FactFunc)GetProcAddress(h, "Factorial");
    if (add && sub && mul && gcd && div && fact)
    {
        printf("Add(7, 5)       = %d\n", add(7, 5));
        printf("Sub(7, 5)       = %d\n", sub(7, 5));
        printf("Mul(7, 5)       = %d\n", mul(7, 5));
        printf("Div(7, 5)       = %.2f\n", div(7, 5));
        printf("Div(7, 0)       = %.2f\n", div(7, 0));
        printf("GCD(48, 18)     = %d\n", gcd(48, 18));
        printf("Factorial(10)   = %llu\n", fact(10));
    }
    else
        printf("Ошибка: не найдены математические функции\n");

    /* --- Тест 3: работа со строкой в адресном пространстве процесса --- */
    printf("\n--- Тест 3: ReverseString ---\n");
    ReverseFunc reverse = (ReverseFunc)GetProcAddress(h, "ReverseString");
    char text[] = "dinamicheskaya biblioteka";
    if (reverse)
    {
        printf("исходная:  %s\n", text);
        reverse(text);
        printf("перевёрнутая: %s\n", text);
    }

    /* --- Тест 4: вызов функции по ординалу (экспорт через .def) --- */
    printf("\n--- Тест 4: вызов по ординалу 100 ---\n");
    HelloFunc byeOrd = (HelloFunc)GetProcAddress(h, MAKEINTRESOURCEA(100));
    if (byeOrd)
        byeOrd();
    else
        printf("Ошибка: функция с ординалом 100 не найдена\n");
    if (!GetProcAddress(h, "Goodbye"))
        printf("по имени Goodbye не находится — экспорт NONAME (код %lu)\n", GetLastError());

    /* --- Тест 5: повторная загрузка, счётчик ссылок, глобальные данные --- */
    printf("\n--- Тест 5: повторная LoadLibrary ---\n");
    IntFunc getLoadCount = (IntFunc)GetProcAddress(h, "GetLoadCount");
    HMODULE h2 = LoadLibraryA(lib);   /* DllMain повторно НЕ вызывается — только +1 к счётчику ссылок */
    printf("h == h2: %s (модуль один и тот же)\n", h == h2 ? "да" : "нет");
    if (getLoadCount)
        printf("GetLoadCount() = %d\n", getLoadCount());
    FreeLibrary(h2);

    HMODULE hm = GetModuleHandleA("TestFunc.dll");
    printf("GetModuleHandle: модуль %s\n", hm ? "загружен в процесс" : "не загружен");

    FreeLibrary(h);   /* последняя ссылка — DLL выгружается, DllMain: PROCESS_DETACH */
    printf("после FreeLibrary: GetModuleHandle = %s\n",
           GetModuleHandleA("TestFunc.dll") ? "ещё загружен" : "NULL (выгружен)");

    /* --- Тест 6: ошибка — нет файла библиотеки --- */
    printf("\n--- Тест 6: нет файла библиотеки ---\n");
    HMODULE hb = LoadLibraryA(missing);
    if (!hb)
        printf("Ошибка: не найден файл библиотеки (код %lu)\n", GetLastError());

    /* --- Тест 7: ошибка — нет функции в библиотеке --- */
    printf("\n--- Тест 7: нет функции в библиотеке ---\n");
    hb = LoadLibraryA(lib);
    if (hb)
    {
        if (!GetProcAddress(hb, "NoSuchFunction"))
            printf("Ошибка: в библиотеке нет функции NoSuchFunction (код %lu)\n", GetLastError());
        FreeLibrary(hb);
    }

    printf("\n=== Конец работы ===\n");
    return 0;
}
