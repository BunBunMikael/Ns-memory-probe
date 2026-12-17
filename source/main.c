#include <switch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <inttypes.h>

#define OUT_DIR "sdmc:/switch/memory_probe"
#define OUT_FILE OUT_DIR "/memory_probe.log"

static FILE *g_log;

static void log_line(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    va_list copy;
    va_copy(copy, ap);
    vprintf(fmt, ap);
    if (g_log) {
        vfprintf(g_log, fmt, copy);
        va_end(copy);
        fflush(g_log);
    }
    va_end(ap);
}

static const char *applet_type_name(AppletType type)
{
    switch (type) {
        case AppletType_None: return "None";
        case AppletType_Default: return "Default";
        case AppletType_Application: return "Application";
        case AppletType_SystemApplet: return "SystemApplet";
        case AppletType_LibraryApplet: return "LibraryApplet";
        case AppletType_OverlayApplet: return "OverlayApplet";
        case AppletType_SystemApplication: return "SystemApplication";
        default: return "Unknown";
    }
}

static void log_info_value(const char *name, InfoType type)
{
    u64 value = 0;
    Result rc = svcGetInfo(&value, type, CUR_PROCESS_HANDLE, 0);
    if (R_SUCCEEDED(rc))
        log_line("%s=%" PRIu64 " (0x%016" PRIx64 ")\n", name, value, value);
    else
        log_line("%s=UNAVAILABLE result=0x%08x\n", name, (unsigned)rc);
}

static void log_syscall_hint(const char *name, u32 svc_id)
{
    log_line("%s_syscall_hinted=%s\n", name,
             envIsSyscallHinted(svc_id) ? "yes" : "no");
}

static void log_resource_limits(void)
{
    // SVC IDs: GetInfo=0x29, GetResourceLimitLimitValue=0x30,
    // GetResourceLimitCurrentValue=0x31, GetResourceLimitPeakValue=0x37.
    log_syscall_hint("get_info", 0x29);
    log_syscall_hint("get_resource_limit_limit", 0x30);
    log_syscall_hint("get_resource_limit_current", 0x31);
    log_syscall_hint("get_resource_limit_peak", 0x37);

    u64 limit_value = 0;
    Result rc = svcGetInfo(&limit_value, InfoType_ResourceLimit, CUR_PROCESS_HANDLE, 0);
    log_line("resource_limit_get_info_result=0x%08x\n", (unsigned)rc);
    if (R_FAILED(rc)) {
        log_line("resource_limit_handle=UNAVAILABLE\n");
        return;
    }

    Handle limit = (Handle)limit_value;
    log_line("resource_limit_handle=0x%08" PRIx64 "\n", limit_value);

    s64 current = 0, maximum = 0, peak = 0;
    rc = svcGetResourceLimitCurrentValue(&current, limit, LimitableResource_Memory);
    if (R_SUCCEEDED(rc))
        log_line("memory_resource_current=%" PRId64 " bytes (%.2f MiB)\n", current, (double)current / 1048576.0);
    else
        log_line("memory_resource_current=UNAVAILABLE result=0x%08x\n", (unsigned)rc);

    rc = svcGetResourceLimitLimitValue(&maximum, limit, LimitableResource_Memory);
    if (R_SUCCEEDED(rc))
        log_line("memory_resource_limit=%" PRId64 " bytes (%.2f MiB)\n", maximum, (double)maximum / 1048576.0);
    else
        log_line("memory_resource_limit=UNAVAILABLE result=0x%08x\n", (unsigned)rc);

    if (envIsSyscallHinted(0x37)) {
        rc = svcGetResourceLimitPeakValue(&peak, limit, LimitableResource_Memory);
        if (R_SUCCEEDED(rc))
            log_line("memory_resource_peak=%" PRId64 " bytes (%.2f MiB)\n", peak, (double)peak / 1048576.0);
        else
            log_line("memory_resource_peak=UNAVAILABLE result=0x%08x\n", (unsigned)rc);
    } else {
        log_line("memory_resource_peak=NOT_HINTED\n");
    }

    svcCloseHandle(limit);
}
static void take_snapshot(const char *label)
{
    AppletType type = appletGetAppletType();

    log_line("\n=== %s ===\n", label);
    log_line("applet_type=%s (%d)\n", applet_type_name(type), (int)type);
    log_line("operation_mode=%d\n", (int)appletGetOperationMode());
    log_line("performance_mode=%d\n", (int)appletGetPerformanceMode());

    log_info_value("total_memory_size", InfoType_TotalMemorySize);
    log_info_value("used_memory_size", InfoType_UsedMemorySize);
    log_info_value("total_non_system_memory_size", InfoType_TotalNonSystemMemorySize);
    log_info_value("used_non_system_memory_size", InfoType_UsedNonSystemMemorySize);
    log_info_value("is_application", InfoType_IsApplication);
    log_info_value("system_resource_size_total", InfoType_SystemResourceSizeTotal);
    log_info_value("system_resource_size_used", InfoType_SystemResourceSizeUsed);
    log_resource_limits();
}

int main(int argc, char **argv)
{
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);

    consoleInit(NULL);
    mkdir(OUT_DIR, 0777);
    g_log = fopen(OUT_FILE, "w");

    printf("Switch Memory Probe\n");
    printf("Read-only launch-context diagnostic\n\n");

    if (g_log) {
        log_line("Switch Memory Probe\n");
        log_line("libnx diagnostic build\n");
        log_line("argc=%d\n", argc);
        for (int i = 0; i < argc; i++)
            log_line("argv[%d]=%s\n", i, argv[i] ? argv[i] : "(null)");
        take_snapshot("STARTUP");
    } else {
        printf("Could not open %s\n", OUT_FILE);
        printf("The measurements will still appear on screen.\n");
        take_snapshot("STARTUP (screen only)");
    }

    printf("\nLog: %s\n", OUT_FILE);
    printf("Press A to take another snapshot.\n");
    printf("Press + to exit.\n");

    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 keys = padGetButtonsDown(&pad);
        if (keys & HidNpadButton_A)
            take_snapshot("MANUAL SNAPSHOT");
        if (keys & HidNpadButton_Plus)
            break;
        consoleUpdate(NULL);
    }

    if (g_log)
        fclose(g_log);
    consoleExit(NULL);
    return 0;
}
