/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * COPYRIGHT:   See COPYING in the top level directory
 * PROJECT:     ReactOS compatibility layer
 * FILE:        sdk/include/reactos/nt10compat.h
 * PURPOSE:     Central NT 10.0 compatibility policy
 */

#ifndef _REACTOS_NT10COMPAT_H_
#define _REACTOS_NT10COMPAT_H_

/*
 * The compatibility version is deliberately separate from the ReactOS
 * product version.  It describes the version exposed to NT-compatible
 * callers, not the version used by resources and build diagnostics.
 */
#define ROS_NT10_COMPAT_MAJOR_VERSION 10UL
#define ROS_NT10_COMPAT_MINOR_VERSION 0UL
#define ROS_NT10_COMPAT_WIN10_BUILD   19045UL
#define ROS_NT10_COMPAT_WIN11_BUILD   22621UL

#ifndef REACTOS_NT_COMPAT_BUILD
#define REACTOS_NT_COMPAT_BUILD ROS_NT10_COMPAT_WIN10_BUILD
#endif

#if (REACTOS_NT_COMPAT_BUILD != ROS_NT10_COMPAT_WIN10_BUILD) && \
    (REACTOS_NT_COMPAT_BUILD != ROS_NT10_COMPAT_WIN11_BUILD)
#error REACTOS_NT_COMPAT_BUILD must be 19045 or 22621
#endif

#define ROS_NT10_COMPAT_IS_WIN11 \
    (REACTOS_NT_COMPAT_BUILD >= ROS_NT10_COMPAT_WIN11_BUILD)

#endif /* _REACTOS_NT10COMPAT_H_ */
