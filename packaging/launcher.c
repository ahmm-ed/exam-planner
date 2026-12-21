// From the repository root with MinGW-w64:
// windres -O coff assets/exam-planner.rc icon.o
// gcc -Os -s -municode -mwindows packaging/launcher.c icon.o -o build/ExamPlanner.exe
#include <windows.h>
#include <wchar.h>

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR args, int show)
{
    static wchar_t folder[32768], exe[32768];
    DWORD length = GetModuleFileNameW(NULL, folder, 32768);
    if (!length || length >= 32768 || !wcsrchr(folder, L'\\'))
        goto error;
    *wcsrchr(folder, L'\\') = 0;
    if (wcscat_s(folder, 32768, L"\\App Files") ||
        wcscpy_s(exe, 32768, folder) ||
        wcscat_s(exe, 32768, L"\\ExamPlanner.exe"))
        goto error;

    STARTUPINFOW startup = {0};
    PROCESS_INFORMATION process = {0};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = (WORD)show;
    if (!CreateProcessW(exe, NULL, NULL, NULL, FALSE, 0, NULL, folder, &startup, &process))
        goto error;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return 0;

error:
    MessageBoxW(NULL, L"Extract the entire ZIP first. Keep the App Files folder beside ExamPlanner.exe.",
                L"NUST Exam Planner", MB_OK | MB_ICONERROR);
    return 1;
}
