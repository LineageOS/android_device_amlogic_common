/*
 * SPDX-FileCopyrightText: The Android Open Source Project
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <stdint.h>
#include <sys/cdefs.h>
#include <tee_client_api.h>

__BEGIN_DECLS

TEEC_Result aml_gatekeeper_connect(TEEC_Context* ctx, TEEC_Session* session);
TEEC_Result aml_gatekeeper_call(TEEC_Session* session, uint32_t cmd, void* in, uint32_t in_size,
                                uint8_t* out, uint32_t* out_size);
void aml_gatekeeper_disconnect(TEEC_Context* ctx, TEEC_Session* session);

__END_DECLS
