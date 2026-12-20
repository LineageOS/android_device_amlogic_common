/*
 * SPDX-FileCopyrightText: The Android Open Source Project
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#define GATEKEEPER_PORT "com.android.trusty.gatekeeper"
#define GATEKEEPER_MAX_BUFFER_LENGTH 1024

enum gatekeeper_command {
    GK_REQ_SHIFT = 1,
    GK_RESP_BIT = 1,

    GK_ENROLL = (0 << GK_REQ_SHIFT),
    GK_VERIFY = (1 << GK_REQ_SHIFT),
    GK_DELETE_USER = (2 << GK_REQ_SHIFT),
    GK_DELETE_ALL_USERS = (3 << GK_REQ_SHIFT),
};

/**
 * gatekeeper_message - Serial header for communicating with GK server
 * @cmd: the command, one of ENROLL, VERIFY. Payload must be a serialized
 *       buffer of the corresponding request object.
 * @payload: start of the serialized command specific payload
 */
struct gatekeeper_message {
    uint32_t cmd;
    uint8_t payload[0];
};

