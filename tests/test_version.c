/* SPDX-License-Identifier: BSD-2-Clause */
/* Copyright (c) 2026, Olaf Razzoli */

#include <stdio.h>
#include <string.h>

#include "apvrtp/apvrtp.h"

int main(void)
{
    const char *version = apvrtp_version();
    if (strcmp(version, "0.1.0") != 0) {
        fprintf(stderr, "unexpected version %s\n", version);
        return 1;
    }
    if (strcmp(apvrtp_status_string(APVRTP_ERR_MALFORMED), "malformed input") != 0) {
        fprintf(stderr, "unexpected status string\n");
        return 1;
    }
    return 0;
}
