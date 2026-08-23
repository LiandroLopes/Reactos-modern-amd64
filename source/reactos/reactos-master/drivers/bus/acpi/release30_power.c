/*
 * Release 3.0 ACPI power-state boundary.
 *
 * This module translates WDM system states to ACPICA states. It deliberately
 * does not emulate Modern Standby/S0ix: that state needs platform-specific
 * firmware and device-runtime coordination not present in this tree.
 *
 * Release 3.0 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.
 */

#include "precomp.h"
#include "include/release30_power.h"

NTSTATUS
NTAPI
Release30PowerPrepareTarget(
    _In_ RELEASE30_POWER_TARGET Target,
    _Out_ PULONG AcpiState,
    _Out_ PBOOLEAN InvokeAcpi)
{
    if (!AcpiState || !InvokeAcpi)
        return STATUS_INVALID_PARAMETER;

    *AcpiState = ACPI_STATE_UNKNOWN;
    *InvokeAcpi = FALSE;

    switch (Target)
    {
        case Release30PowerWorking:
            return STATUS_SUCCESS;

        case Release30PowerS1:
            *AcpiState = ACPI_STATE_S1;
            *InvokeAcpi = TRUE;
            return STATUS_SUCCESS;

        case Release30PowerS2:
            *AcpiState = ACPI_STATE_S2;
            *InvokeAcpi = TRUE;
            return STATUS_SUCCESS;

        case Release30PowerS3:
            *AcpiState = ACPI_STATE_S3;
            *InvokeAcpi = TRUE;
            return STATUS_SUCCESS;

        case Release30PowerS4:
            *AcpiState = ACPI_STATE_S4;
            *InvokeAcpi = TRUE;
            return STATUS_SUCCESS;

        case Release30PowerS5:
            *AcpiState = ACPI_STATE_S5;
            *InvokeAcpi = TRUE;
            return STATUS_SUCCESS;

        case Release30PowerS0ix:
            /* No STATUS_SUCCESS fallback for an unimplemented sleep model. */
            return STATUS_NOT_SUPPORTED;

        default:
            return STATUS_INVALID_PARAMETER;
    }
}

NTSTATUS
NTAPI
Release30PowerTranslateSystemState(
    _In_ SYSTEM_POWER_STATE SystemState,
    _Out_ PULONG AcpiState,
    _Out_ PBOOLEAN InvokeAcpi)
{
    RELEASE30_POWER_TARGET Target;

    switch (SystemState)
    {
        case PowerSystemWorking:
            Target = Release30PowerWorking;
            break;

        case PowerSystemSleeping1:
            Target = Release30PowerS1;
            break;

        case PowerSystemSleeping2:
            Target = Release30PowerS2;
            break;

        case PowerSystemSleeping3:
            Target = Release30PowerS3;
            break;

        case PowerSystemHibernate:
            Target = Release30PowerS4;
            break;

        case PowerSystemShutdown:
            Target = Release30PowerS5;
            break;

        default:
            return STATUS_NOT_SUPPORTED;
    }

    return Release30PowerPrepareTarget(Target, AcpiState, InvokeAcpi);
}
