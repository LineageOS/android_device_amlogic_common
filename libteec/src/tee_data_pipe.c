/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <tee_client_api.h>
#include <tee_client_api_extensions.h>

#ifndef __aligned
#define __aligned(x) __attribute__((__aligned__(x)))
#endif
#include <linux/tee.h>

#define DATA_PIPE_MAGIC		0x414d4c4f	/* "OLMA" */
#define DATA_PIPE_BUF_SIZE	0x80000

struct data_pipe_descriptor {
	uint32_t magic;
	TEEC_Context ctx;
	uint32_t pipe_id;
	uint32_t type;
};

static const char *data_pipe_name(uint32_t type)
{
	switch (type) {
	case TEEC_DATA_PIPE_TYPE_CLIENT:
		return "Client";
	case TEEC_DATA_PIPE_TYPE_SERVER:
		return "Server";
	default:
		return "Client/Server";
	}
}

#define DP_ERR(type, fmt, ...) \
	printf("[Data Pipe %s] [Error] [Function: %s, Line: %d] " fmt "\n", \
	       data_pipe_name(type), __func__, __LINE__, ##__VA_ARGS__)

static bool data_pipe_valid(TEEC_DataPipeHandle handle, const char *func,
			    int line)
{
	if (!handle) {
		printf("[Data Pipe Client/Server] [Error] [Function: %s, Line: %d] handle can not be NULL\n",
		       func, line);
		return false;
	}

	if (handle->magic != DATA_PIPE_MAGIC) {
		printf("[Data Pipe Client/Server] [Error] [Function: %s, Line: %d] handle is incorrect or had been closed\n",
		       func, line);
		return false;
	}

	return true;
}

TEEC_Result TEEC_SocketOpen(uint32_t type, TEEC_DataPipeHandle *handle)
{
	struct tee_ioctl_data_pipe_context arg;
	struct data_pipe_descriptor *desc;
	TEEC_Result res;
	int rc;

	if (!handle) {
		DP_ERR(type, "handle can not be NULL");
		return TEEC_ERROR_BAD_PARAMETERS;
	}

	desc = calloc(1, sizeof(*desc));
	if (!desc) {
		DP_ERR(type, "malloc data_pipe_descriptor_t failed");
		return TEEC_ERROR_OUT_OF_MEMORY;
	}
	desc->type = type;

	res = TEEC_InitializeContext(NULL, &desc->ctx);
	if (res != TEEC_SUCCESS) {
		free(desc);
		DP_ERR(type, "TEEC_InitializeContext failed, return 0x%08X", res);
		return res;
	}

	memset(&arg, 0, sizeof(arg));
	arg.size = DATA_PIPE_BUF_SIZE;
	arg.type = type;
	rc = ioctl(desc->ctx.fd, TEE_IOC_OPEN_DATA_PIPE, &arg);
	if (rc) {
		TEEC_FinalizeContext(&desc->ctx);
		free(desc);
		DP_ERR(type, "ioctl(TEE_IOC_OPEN_DATA_PIPE) failed, return 0x%08X",
		       rc);
		return rc;
	}

	desc->pipe_id = arg.pipe_id;
	desc->magic = DATA_PIPE_MAGIC;
	*handle = desc;

	return TEEC_SUCCESS;
}

TEEC_Result TEEC_SocketClose(TEEC_DataPipeHandle handle)
{
	struct tee_ioctl_data_pipe_context arg;
	int rc;

	if (!data_pipe_valid(handle, __func__, __LINE__))
		return TEEC_ERROR_BAD_PARAMETERS;

	memset(&arg, 0, sizeof(arg));
	arg.pipe_id = handle->pipe_id;
	handle->magic = 0;

	rc = ioctl(handle->ctx.fd, TEE_IOC_CLOSE_DATA_PIPE, &arg);
	if (rc)
		DP_ERR(handle->type,
		       "ioctl(TEE_IOC_CLOSE_DATA_PIPE) failed, return 0x%08X",
		       rc);

	TEEC_FinalizeContext(&handle->ctx);
	free(handle);

	return rc;
}

static TEEC_Result data_pipe_transfer(TEEC_DataPipeHandle handle,
				      unsigned long request, void *buf,
				      size_t *len)
{
	struct tee_ioctl_data_pipe_context arg;
	int rc;

	memset(&arg, 0, sizeof(arg));
	arg.pipe_id = handle->pipe_id;
	arg.type = handle->type;
	arg.buf_ptr = (uintptr_t)buf;
	arg.buf_len = *len;

	rc = ioctl(handle->ctx.fd, request, &arg);
	if (rc)
		return rc;

	*len = arg.buf_len;

	return TEEC_SUCCESS;
}

TEEC_Result TEEC_SocketRead(TEEC_DataPipeHandle handle, void *buf,
			    size_t *len)
{
	TEEC_Result res;

	if (!data_pipe_valid(handle, __func__, __LINE__))
		return TEEC_ERROR_BAD_PARAMETERS;

	if (!buf || !len) {
		DP_ERR(handle->type, "parameters can not be NULL");
		return TEEC_ERROR_BAD_PARAMETERS;
	}

	res = data_pipe_transfer(handle, TEE_IOC_READ_PIPE_DATA, buf, len);
	if (res != TEEC_SUCCESS)
		DP_ERR(handle->type,
		       "ioctl(TEE_IOC_READ_PIPE_DATA) failed, return 0x%08X",
		       res);

	return res;
}

TEEC_Result TEEC_SocketWrite(TEEC_DataPipeHandle handle, void *buf,
			     size_t *len)
{
	TEEC_Result res;

	if (!data_pipe_valid(handle, __func__, __LINE__))
		return TEEC_ERROR_BAD_PARAMETERS;

	if (!buf || !len) {
		DP_ERR(handle->type, "parameters can not be NULL");
		return TEEC_ERROR_BAD_PARAMETERS;
	}

	res = data_pipe_transfer(handle, TEE_IOC_WRITE_PIPE_DATA, buf, len);
	if (res != TEEC_SUCCESS)
		DP_ERR(handle->type,
		       "ioctl(TEE_IOC_WRITE_PIPE_DATA) failed, return 0x%08X",
		       res);

	return res;
}

TEEC_Result TEEC_SocketListen(uint32_t backlog)
{
	TEEC_Context ctx = { 0 };
	TEEC_Result res;
	int rc;

	if (!backlog) {
		DP_ERR(TEEC_DATA_PIPE_TYPE_SERVER, "backlog must be > 0");
		return TEEC_ERROR_BAD_PARAMETERS;
	}

	res = TEEC_InitializeContext(NULL, &ctx);
	if (res != TEEC_SUCCESS) {
		DP_ERR(TEEC_DATA_PIPE_TYPE_SERVER,
		       "TEEC_InitializeContext failed, return 0x%08X", res);
		return res;
	}

	rc = ioctl(ctx.fd, TEE_IOC_LISTEN_DATA_PIPE, &backlog);
	if (rc)
		DP_ERR(TEEC_DATA_PIPE_TYPE_SERVER,
		       "ioctl(TEE_IOC_LISTEN_DATA_PIPE) failed, return 0x%08X",
		       rc);

	TEEC_FinalizeContext(&ctx);

	return rc;
}

TEEC_Result TEEC_SocketAccept(TEEC_DataPipeHandle *handle)
{
	struct data_pipe_descriptor *desc;
	TEEC_Result res;
	int rc;

	if (!handle) {
		DP_ERR(TEEC_DATA_PIPE_TYPE_SERVER, "handle can not be NULL");
		return TEEC_ERROR_BAD_PARAMETERS;
	}

	desc = calloc(1, sizeof(*desc));
	if (!desc) {
		DP_ERR(TEEC_DATA_PIPE_TYPE_SERVER,
		       "malloc data_pipe_descriptor_t failed");
		return TEEC_ERROR_OUT_OF_MEMORY;
	}
	desc->type = TEEC_DATA_PIPE_TYPE_SERVER;

	res = TEEC_InitializeContext(NULL, &desc->ctx);
	if (res != TEEC_SUCCESS) {
		free(desc);
		DP_ERR(TEEC_DATA_PIPE_TYPE_SERVER,
		       "TEEC_InitializeContext failed, return 0x%08X", res);
		return res;
	}

	rc = ioctl(desc->ctx.fd, TEE_IOC_ACCEPT_DATA_PIPE, &desc->pipe_id);
	if (rc) {
		TEEC_FinalizeContext(&desc->ctx);
		free(desc);
		DP_ERR(TEEC_DATA_PIPE_TYPE_SERVER,
		       "ioctl(TEE_IOC_ACCEPT_DATA_PIPE) failed, return 0x%08X",
		       rc);
		return rc;
	}

	desc->magic = DATA_PIPE_MAGIC;
	*handle = desc;

	return TEEC_SUCCESS;
}
