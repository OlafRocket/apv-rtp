/* SPDX-License-Identifier: BSD-2-Clause */
/* Copyright (c) 2026, Olaf Razzoli */

#include "apvrtp/apvrtp.h"

#define APVRTP_STR_(x) #x
#define APVRTP_STR(x) APVRTP_STR_(x)

const char *apvrtp_version(void)
{
    return APVRTP_STR(APVRTP_VERSION_MAJOR) "." APVRTP_STR(
        APVRTP_VERSION_MINOR) "." APVRTP_STR(APVRTP_VERSION_PATCH);
}

const char *apvrtp_status_string(apvrtp_status status)
{
    switch (status) {
    case APVRTP_OK:
        return "ok";
    case APVRTP_DONE:
        return "done";
    case APVRTP_ERR_INVALID_ARG:
        return "invalid argument";
    case APVRTP_ERR_MALFORMED:
        return "malformed input";
    case APVRTP_ERR_LIMIT:
        return "configured limit exceeded";
    case APVRTP_ERR_NO_SPACE:
        return "output buffer too small";
    case APVRTP_ERR_UNSUPPORTED:
        return "unsupported or reserved value";
    case APVRTP_ERR_NO_MEMORY:
        return "out of memory";
    }
    return "unknown status";
}
