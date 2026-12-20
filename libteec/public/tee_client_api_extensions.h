/*
 * SPDX-FileCopyrightText: Linaro Limited
 * SPDX-License-Identifier: BSD-2-Clause
 */

#ifndef TEE_CLIENT_API_EXTENSIONS_H
#define TEE_CLIENT_API_EXTENSIONS_H

#include <tee_client_api.h>

/**
 * TEEC_RegisterMemoryFileDescriptor() - Register a block of existing memory as
 * a shared block within the scope of the specified context.
 *
 * @param context    The initialized TEE context structure in which scope to
 *                   open the session.
 * @param sharedMem  pointer to the shared memory structure to register.
 * @param fd         file descriptor of the target memory.
 *
 * @return TEEC_SUCCESS              The registration was successful.
 * @return TEEC_ERROR_OUT_OF_MEMORY  Memory exhaustion.
 * @return TEEC_Result               Something failed.
 */
TEEC_Result TEEC_RegisterSharedMemoryFileDescriptor(TEEC_Context *context,
						    TEEC_SharedMemory *sharedMem,
						    int fd);

/*
 * Amlogic data pipe extension
 */

#define TEEC_DATA_PIPE_TYPE_CLIENT	0
#define TEEC_DATA_PIPE_TYPE_SERVER	1

typedef struct data_pipe_descriptor *TEEC_DataPipeHandle;

/**
 * TEEC_SocketOpen() - Open a data pipe to the TEE.
 *
 * @param type    Data pipe type, TEEC_DATA_PIPE_TYPE_*.
 * @param handle  Returns the data pipe handle.
 */
TEEC_Result TEEC_SocketOpen(uint32_t type, TEEC_DataPipeHandle *handle);

/**
 * TEEC_SocketClose() - Close a data pipe.
 *
 * @param handle  Data pipe handle.
 */
TEEC_Result TEEC_SocketClose(TEEC_DataPipeHandle handle);

/**
 * TEEC_SocketRead() - Read from a data pipe.
 *
 * @param handle  Data pipe handle.
 * @param buf     Buffer to read into.
 * @param len     Size of the buffer, number of bytes read on return.
 */
TEEC_Result TEEC_SocketRead(TEEC_DataPipeHandle handle, void *buf,
			    size_t *len);

/**
 * TEEC_SocketWrite() - Write to a data pipe.
 *
 * @param handle  Data pipe handle.
 * @param buf     Buffer to write from.
 * @param len     Size of the buffer, number of bytes written on return.
 */
TEEC_Result TEEC_SocketWrite(TEEC_DataPipeHandle handle, void *buf,
			     size_t *len);

/**
 * TEEC_SocketListen() - Listen for data pipe connections from the TEE.
 *
 * @param backlog  Maximum number of pending connections, must be > 0.
 */
TEEC_Result TEEC_SocketListen(uint32_t backlog);

/**
 * TEEC_SocketAccept() - Accept a data pipe connection from the TEE.
 *
 * @param handle  Returns the server data pipe handle.
 */
TEEC_Result TEEC_SocketAccept(TEEC_DataPipeHandle *handle);

#endif /* TEE_CLIENT_API_EXTENSIONS_H */
