/*
 * SPDX-FileCopyrightText: The Android Open Source Project
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "AmlogicGateKeeper"

#include <string.h>
#include <time.h>

#include <log/log.h>

#include "amlogic_gatekeeper_ipc.h"

static const TEEC_UUID kGatekeeperTaUuid = {
        0x2088528d, 0x102a, 0x4716, {0xb9, 0x40, 0x23, 0xfd, 0x9b, 0xe0, 0x4a, 0xdf}};

/* Tells the TA the current boot time, used for its failure record timeouts. */
#define GK_SET_BOOT_TIME 0x20000

static uint64_t boot_time_ms(void) {
    struct timespec ts;

    if (clock_gettime(CLOCK_BOOTTIME, &ts) < 0) {
        return 0;
    }

    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

TEEC_Result aml_gatekeeper_connect(TEEC_Context* ctx, TEEC_Session* session) {
    TEEC_Operation op;
    uint32_t origin = 0;
    TEEC_Result res;

    res = TEEC_InitializeContext(NULL, ctx);
    if (res != TEEC_SUCCESS) {
        ALOGD("TEEC_InitializeContext failed with error = %x\n", res);
        return res;
    }

    res = TEEC_OpenSession(ctx, session, &kGatekeeperTaUuid, TEEC_LOGIN_PUBLIC, NULL, NULL,
                           &origin);
    if (res != TEEC_SUCCESS) {
        ALOGD("TEEC_Opensession failed with code 0x%x origin 0x%x", res, origin);
        TEEC_FinalizeContext(ctx);
        return res;
    }

    uint64_t now = boot_time_ms();

    memset(&op, 0, sizeof(op));
    op.paramTypes = TEEC_PARAM_TYPES(TEEC_VALUE_INPUT, TEEC_NONE, TEEC_NONE, TEEC_NONE);
    op.params[0].value.a = (uint32_t)(now >> 32);
    op.params[0].value.b = (uint32_t)now;

    res = TEEC_InvokeCommand(session, GK_SET_BOOT_TIME, &op, NULL);
    ALOGD("create id: %d, ctx: %p, ctx: %p\n", session->session_id, session->ctx, ctx);

    return res;
}

TEEC_Result aml_gatekeeper_call(TEEC_Session* session, uint32_t cmd, void* in, uint32_t in_size,
                                uint8_t* out, uint32_t* out_size) {
    TEEC_Operation op;
    uint32_t origin = 0;
    TEEC_Result res;

    memset(&op, 0, sizeof(op));
    op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT, TEEC_MEMREF_TEMP_OUTPUT,
                                     TEEC_VALUE_OUTPUT, TEEC_NONE);
    op.params[0].tmpref.buffer = in;
    op.params[0].tmpref.size = in_size;
    op.params[1].tmpref.buffer = out;
    op.params[1].tmpref.size = *out_size;

    ALOGD("id: %d, ctx: %p, cmd: %d\n", session->session_id, session->ctx, cmd);

    res = TEEC_InvokeCommand(session, cmd, &op, &origin);
    if (res != TEEC_SUCCESS) {
        ALOGE("Invoke cmd: %u failed with res(%x), ret_orig(%x), return(%d)\n", cmd, res, origin,
              op.params[2].value.a);
        return res;
    }

    *out_size = op.params[2].value.b;

    return res;
}

void aml_gatekeeper_disconnect(TEEC_Context* ctx, TEEC_Session* session) {
    TEEC_CloseSession(session);
    TEEC_FinalizeContext(ctx);
}
