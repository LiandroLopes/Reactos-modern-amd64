/*
 * Release 3.0 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.
 * Historical ReactOS credits are preserved in the ACPI driver sources.
 */

#ifndef REACTOS_RELEASE30_POWER_CONTRACT_H
#define REACTOS_RELEASE30_POWER_CONTRACT_H

#include <ntddk.h>
#include <acpiioct.h>

#define RELEASE30_POWER_CONTRACT_VERSION 1U

/* These values describe requested transitions; they do not grant capability. */
typedef enum _RELEASE30_POWER_TARGET
{
    Release30PowerWorking = 0,
    Release30PowerS1,
    Release30PowerS2,
    Release30PowerS3,
    Release30PowerS4,
    Release30PowerS0ix,
    Release30PowerS5
} RELEASE30_POWER_TARGET;

typedef struct _RELEASE30_POWER_CAPABILITIES
{
    ULONG Version;
    BOOLEAN AcpiPresent;
    BOOLEAN S3Advertised;
    BOOLEAN S4Advertised;
    BOOLEAN S0ixAdvertised;
    BOOLEAN SystemTransitionInProgress;
    SYSTEM_POWER_STATE CurrentSystemState;
} RELEASE30_POWER_CAPABILITIES, *PRELEASE30_POWER_CAPABILITIES;

typedef struct _RELEASE30_POWER_TRANSITION_RESULT
{
    RELEASE30_POWER_TARGET Target;
    NTSTATUS Status;
    BOOLEAN AcpiMethodInvoked;
    BOOLEAN DevicesQuiesced;
    BOOLEAN RollbackAttempted;
} RELEASE30_POWER_TRANSITION_RESULT, *PRELEASE30_POWER_TRANSITION_RESULT;

static __inline BOOLEAN
Release30PowerTargetRequiresBackend(RELEASE30_POWER_TARGET Target)
{
    return Target == Release30PowerS1 ||
           Target == Release30PowerS2 ||
           Target == Release30PowerS3 ||
           Target == Release30PowerS4 ||
           Target == Release30PowerS0ix ||
           Target == Release30PowerS5;
}

NTSTATUS
NTAPI
Release30PowerPrepareTarget(
    _In_ RELEASE30_POWER_TARGET Target,
    _Out_ PULONG AcpiState,
    _Out_ PBOOLEAN InvokeAcpi);

NTSTATUS
NTAPI
Release30PowerTranslateSystemState(
    _In_ SYSTEM_POWER_STATE SystemState,
    _Out_ PULONG AcpiState,
    _Out_ PBOOLEAN InvokeAcpi);

#endif /* REACTOS_RELEASE30_POWER_CONTRACT_H */
