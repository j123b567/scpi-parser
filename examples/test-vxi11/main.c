/**
 * @brief  VXI-11 SCPI server
 *
 * Rule numbers refer to VXI-11 Revision 1.0 and VXI-11.3.
 *
 * The server has one thread. A request that waits for a lock or for data
 * serves requests of other connections in the meantime. Such nested requests
 * finish in reverse order, so a reply can be delayed by a later request. An
 * incomplete RPC message blocks the server until the timeout of libtirpc.
 */

#define _GNU_SOURCE /* POLLRDHUP */
#include "vxi11.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <rpc/pmap_clnt.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include "../common/scpi-def.h"
#include "scpi/scpi.h"

#define DEVICE_NAME "inst0" /* VXI-11.3 RULE B.1.2 */
#define MAX_RECV_SIZE 1024 /* RULE B.6.3 */
#define MAX_LINKS 16
#define MAX_HANDLE_SIZE 40
#define INTR_CONNECT_TIMEOUT 5 /* seconds */
#define HANGUP_CHECK_INTERVAL 500 /* milliseconds */

/* VXI-11 Table B.2 */
enum {
    VXI11_ERROR_NO_ERROR = 0,
    VXI11_ERROR_DEVICE_NOT_ACCESSIBLE = 3,
    VXI11_ERROR_INVALID_LINK = 4,
    VXI11_ERROR_PARAMETER_ERROR = 5,
    VXI11_ERROR_CHANNEL_NOT_ESTABLISHED = 6,
    VXI11_ERROR_OPERATION_NOT_SUPPORTED = 8,
    VXI11_ERROR_OUT_OF_RESOURCES = 9,
    VXI11_ERROR_DEVICE_LOCKED = 11,
    VXI11_ERROR_NO_LOCK_HELD = 12,
    VXI11_ERROR_IO_TIMEOUT = 15,
    VXI11_ERROR_ABORT = 23,
    VXI11_ERROR_CHANNEL_ALREADY_ESTABLISHED = 29
};

/* VXI-11 Figure B.16 */
enum {
    VXI11_FLAG_WAITLOCK = 0x01,
    VXI11_FLAG_END = 0x08,
    VXI11_FLAG_TERMCHRSET = 0x80
};

/* VXI-11 Table B.7 */
enum {
    VXI11_REASON_REQCNT = 1,
    VXI11_REASON_CHR = 2,
    VXI11_REASON_END = 4
};

typedef enum {
    LINK_FREE,
    LINK_IDLE,
    LINK_WAITING,
    LINK_ABORTED
} link_state_t;

typedef struct {
    link_state_t state;
    Device_Link lid;
    int fd; /* core connection */
    bool_t srq_enabled;
    char handle[MAX_HANDLE_SIZE];
    u_int handle_len;
} device_link_t;

static device_link_t links[MAX_LINKS];
static device_link_t* lock_owner = NULL;
static CLIENT* intr_channels[FD_SETSIZE]; /* indexed by core connection */
static fd_set waiting_fds; /* connections with a request in progress */
static u_short abort_port;

/* output queue, MAV is set when it holds a complete response message */
static char* output_data = NULL;
static size_t output_size = 0;
static size_t output_wr = 0;
static size_t output_rd = 0;

/* IEEE 488.2 11.3.3 */
static bool_t rqs = FALSE;

/* RQS falls together with MSS */
static void rqs_update(void)
{
    if (!(SCPI_RegGet(&scpi_context, SCPI_REG_STB) & STB_SRQ)) {
        rqs = FALSE;
    }
}

static void output_clear(void)
{
    output_wr = 0;
    output_rd = 0;
    SCPI_RegClearBits(&scpi_context, SCPI_REG_STB, STB_MAV);
    rqs_update();
}

static bool_t output_ready(void)
{
    return (SCPI_RegGet(&scpi_context, SCPI_REG_STB) & STB_MAV) != 0;
}

/* IEEE 488.2 6.3.2.3: new message before the response was read */
static void output_interrupt(void)
{
    if (output_ready()) {
        output_clear();
        SCPI_ErrorPush(&scpi_context, SCPI_ERROR_QUERY_INTERRUPTED);
    }
}

size_t SCPI_Write(scpi_t* context, const char* data, size_t len)
{
    (void)context;

    output_interrupt();

    if (len > output_size - output_wr) {
        size_t size = 2 * (output_wr + len);
        char* p = (char*)realloc(output_data, size);
        if (p == NULL) {
            return 0;
        }
        output_data = p;
        output_size = size;
    }
    memcpy(output_data + output_wr, data, len);
    output_wr += len;
    return len;
}

scpi_result_t SCPI_Flush(scpi_t* context)
{
    if (output_wr > 0) {
        SCPI_RegSetBits(context, SCPI_REG_STB, STB_MAV);
    }
    return SCPI_RES_OK;
}

int SCPI_Error(scpi_t* context, int_fast16_t err)
{
    (void)context;
    /* BEEP */
    fprintf(stderr, "**ERROR: %d, \"%s\"\r\n", (int16_t)err, SCPI_ErrorTranslate(err));
    return 0;
}

static void send_srq(const device_link_t* link)
{
    /* zero timeout: do not wait for the reply, the controller may be waiting for us */
    static const struct timeval no_wait = { 0, 0 };
    CLIENT* clnt = intr_channels[link->fd];
    Device_SrqParms parms;
    char replies[256];
    int fd;

    if (!link->srq_enabled || clnt == NULL) {
        return;
    }

    /* drop replies to previous calls */
    if (clnt_control(clnt, CLGET_FD, (char*)&fd)) {
        while (recv(fd, replies, sizeof(replies), MSG_DONTWAIT) > 0) {
        }
    }

    parms.handle.handle_val = (char*)link->handle;
    parms.handle.handle_len = link->handle_len;
    clnt_call(clnt, device_intr_srq, (xdrproc_t)xdr_Device_SrqParms, (caddr_t)&parms,
        (xdrproc_t)xdr_void, NULL, no_wait);
}

scpi_result_t SCPI_Control(scpi_t* context, scpi_ctrl_name_t ctrl, scpi_reg_val_t val)
{
    (void)context;

    if (SCPI_CTRL_SRQ == ctrl) {
        fprintf(stderr, "**SRQ: 0x%X (%d)\r\n", val, val);
        /* VXI-11.3 RULE B.4.11 */
        if (!rqs) {
            int i;
            rqs = TRUE;
            for (i = 0; i < MAX_LINKS; i++) {
                if (links[i].state != LINK_FREE) {
                    send_srq(&links[i]);
                }
            }
        }
    } else {
        fprintf(stderr, "**CTRL %02x: 0x%X (%d)\r\n", ctrl, val, val);
    }
    return SCPI_RES_OK;
}

scpi_result_t SCPI_Reset(scpi_t* context)
{
    (void)context;

    fprintf(stderr, "**Reset\r\n");
    return SCPI_RES_OK;
}

scpi_result_t SCPI_SystemCommTcpipControlQ(scpi_t* context)
{
    (void)context;

    return SCPI_RES_ERR;
}

static void link_free(device_link_t* link)
{
    if (lock_owner == link) {
        lock_owner = NULL;
    }
    memset(link, 0, sizeof(*link));
}

static void intr_channel_close(int fd)
{
    if (intr_channels[fd] != NULL) {
        clnt_destroy(intr_channels[fd]);
        intr_channels[fd] = NULL;
    }
}

/* RULE B.4.5 */
static void release_closed_connection(int fd)
{
    int i;

    if (FD_ISSET(fd, &svc_fdset)) {
        return;
    }
    for (i = 0; i < MAX_LINKS; i++) {
        if (links[i].state != LINK_FREE && links[i].fd == fd) {
            link_free(&links[i]);
        }
    }
    intr_channel_close(fd);
}

/* Serve one connection which does not have a request in progress */
static void serve(struct timeval* timeout)
{
    static int last_fd = 0;
    fd_set fds = svc_fdset;
    int i;

    for (i = 0; i < FD_SETSIZE; i++) {
        if (FD_ISSET(i, &waiting_fds)) {
            FD_CLR(i, &fds);
        }
    }

    if (select(FD_SETSIZE, &fds, NULL, NULL, timeout) <= 0) {
        return;
    }

    for (i = 1; i <= FD_SETSIZE; i++) {
        int fd = (last_fd + i) % FD_SETSIZE;
        if (FD_ISSET(fd, &fds)) {
            last_fd = fd;
            FD_ZERO(&fds);
            FD_SET(fd, &fds);
            svc_getreqset(&fds);
            release_closed_connection(fd);
            return;
        }
    }
}

static int64_t now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static bool_t is_closed(int fd)
{
    struct pollfd pfd;
    pfd.fd = fd;
    pfd.events = POLLRDHUP;
    return poll(&pfd, 1, 0) > 0;
}

/* RULE B.4.5: abort requests and release locks of clients that hung up */
static void check_waiting_connections(void)
{
    int i;
    for (i = 0; i < MAX_LINKS; i++) {
        device_link_t* link = &links[i];
        if (link->state != LINK_FREE && FD_ISSET(link->fd, &waiting_fds) && is_closed(link->fd)) {
            if (link->state == LINK_WAITING) {
                link->state = LINK_ABORTED;
            }
            if (lock_owner == link) {
                lock_owner = NULL;
            }
        }
    }
}

/**
 * Serve other connections once
 * @param fd connection with the waiting request
 * @param link link of the waiting request or NULL
 * @param deadline
 * @param timeout_error error returned after the deadline
 */
static Device_ErrorCode wait_once(int fd, device_link_t* link, int64_t deadline, Device_ErrorCode timeout_error)
{
    int64_t remaining = deadline - now_ms();
    struct timeval timeout;

    if (remaining <= 0) {
        return timeout_error;
    }
    if (remaining > HANGUP_CHECK_INTERVAL) {
        remaining = HANGUP_CHECK_INTERVAL;
    }
    timeout.tv_sec = remaining / 1000;
    timeout.tv_usec = (remaining % 1000) * 1000;

    if (link != NULL) {
        link->state = LINK_WAITING;
    }
    FD_SET(fd, &waiting_fds);
    serve(&timeout);
    check_waiting_connections();
    FD_CLR(fd, &waiting_fds);
    if (link != NULL) {
        link_state_t state = link->state;
        link->state = LINK_IDLE;
        if (state == LINK_ABORTED) {
            return VXI11_ERROR_ABORT;
        }
    }
    return is_closed(fd) ? VXI11_ERROR_ABORT : VXI11_ERROR_NO_ERROR;
}

static bool_t locked_by_other(const device_link_t* link)
{
    return lock_owner != NULL && lock_owner != link;
}

static Device_ErrorCode wait_for_lock(int fd, device_link_t* link, u_long lock_timeout)
{
    int64_t deadline = now_ms() + (int64_t)lock_timeout;
    Device_ErrorCode error = VXI11_ERROR_NO_ERROR;

    while (error == VXI11_ERROR_NO_ERROR && locked_by_other(link)) {
        error = wait_once(fd, link, deadline, VXI11_ERROR_DEVICE_LOCKED);
    }
    return error;
}

static device_link_t* link_find(Device_Link lid)
{
    int i;
    for (i = 0; i < MAX_LINKS; i++) {
        if (links[i].state != LINK_FREE && links[i].lid == lid) {
            return &links[i];
        }
    }
    return NULL;
}

/* Find the link of this connection */
static device_link_t* link_get(Device_Link lid, struct svc_req* rqstp)
{
    device_link_t* link = link_find(lid);
    return (link != NULL && link->fd == rqstp->rq_xprt->xp_fd) ? link : NULL;
}

/* Find the link and get access to the device */
static Device_ErrorCode link_access(Device_Link lid, Device_Flags flags, u_long lock_timeout,
    struct svc_req* rqstp, device_link_t** link)
{
    *link = link_get(lid, rqstp);
    if (*link == NULL) {
        return VXI11_ERROR_INVALID_LINK;
    }
    return wait_for_lock((*link)->fd, *link, (flags & VXI11_FLAG_WAITLOCK) ? lock_timeout : 0);
}

bool_t device_abort_1_svc(Device_Link* argp, Device_Error* result, struct svc_req* rqstp)
{
    device_link_t* link = link_find(*argp);
    (void)rqstp;

    if (link == NULL) {
        result->error = VXI11_ERROR_INVALID_LINK;
        return TRUE;
    }
    if (link->state == LINK_WAITING) {
        link->state = LINK_ABORTED;
    }
    result->error = VXI11_ERROR_NO_ERROR;
    return TRUE;
}

bool_t create_link_1_svc(Create_LinkParms* argp, Create_LinkResp* result, struct svc_req* rqstp)
{
    static Device_Link last_lid = 0;
    int fd = rqstp->rq_xprt->xp_fd;
    device_link_t* link = NULL;
    int i;

    memset(result, 0, sizeof(*result));
    result->abortPort = abort_port;
    result->maxRecvSize = MAX_RECV_SIZE;

    if (strcmp(argp->device, DEVICE_NAME) != 0) {
        result->error = VXI11_ERROR_DEVICE_NOT_ACCESSIBLE;
        return TRUE;
    }

    if (argp->lockDevice) {
        result->error = wait_for_lock(fd, NULL, argp->lock_timeout);
        if (result->error != VXI11_ERROR_NO_ERROR) {
            return TRUE;
        }
    }

    for (i = 0; i < MAX_LINKS && link == NULL; i++) {
        if (links[i].state == LINK_FREE) {
            link = &links[i];
        }
    }
    if (link == NULL) {
        result->error = VXI11_ERROR_OUT_OF_RESOURCES;
        return TRUE;
    }

    do {
        last_lid = (last_lid % INT32_MAX) + 1;
    } while (link_find(last_lid) != NULL);
    link->state = LINK_IDLE;
    link->lid = last_lid;
    link->fd = fd;
    if (argp->lockDevice) {
        lock_owner = link;
    }
    result->lid = link->lid;
    return TRUE;
}

bool_t destroy_link_1_svc(Device_Link* argp, Device_Error* result, struct svc_req* rqstp)
{
    device_link_t* link = link_get(*argp, rqstp);

    if (link == NULL) {
        result->error = VXI11_ERROR_INVALID_LINK;
        return TRUE;
    }
    link_free(link);
    result->error = VXI11_ERROR_NO_ERROR;
    return TRUE;
}

bool_t device_write_1_svc(Device_WriteParms* argp, Device_WriteResp* result, struct svc_req* rqstp)
{
    device_link_t* link;

    memset(result, 0, sizeof(*result));
    result->error = link_access(argp->lid, argp->flags, argp->lock_timeout, rqstp, &link);
    if (result->error != VXI11_ERROR_NO_ERROR) {
        return TRUE;
    }
    /* RULE B.6.16 */
    if (argp->data.data_len > MAX_RECV_SIZE) {
        result->error = VXI11_ERROR_PARAMETER_ERROR;
        return TRUE;
    }
    /* OBSERVATION B.6.6 */
    if (argp->data.data_len > 0) {
        output_interrupt();
        SCPI_Input(&scpi_context, argp->data.data_val, (int)argp->data.data_len);
        if (argp->flags & VXI11_FLAG_END) {
            SCPI_Input(&scpi_context, NULL, 0);
        }
        rqs_update();
    }
    result->size = argp->data.data_len;
    return TRUE;
}

bool_t device_read_1_svc(Device_ReadParms* argp, Device_ReadResp* result, struct svc_req* rqstp)
{
    device_link_t* link;
    int64_t deadline;
    size_t len;

    memset(result, 0, sizeof(*result));
    result->error = link_access(argp->lid, argp->flags, argp->lock_timeout, rqstp, &link);
    if (result->error != VXI11_ERROR_NO_ERROR) {
        return TRUE;
    }
    if (argp->requestSize == 0) {
        result->reason = VXI11_REASON_REQCNT;
        return TRUE;
    }

    deadline = now_ms() + (int64_t)argp->io_timeout;
    while (!output_ready() || locked_by_other(link)) {
        result->error = wait_once(link->fd, link, deadline, VXI11_ERROR_IO_TIMEOUT);
        if (result->error != VXI11_ERROR_NO_ERROR) {
            if (result->error == VXI11_ERROR_IO_TIMEOUT && !locked_by_other(link)) {
                /* IEEE 488.2 6.3.2.2 */
                SCPI_InputClear(&scpi_context);
                output_clear();
                SCPI_ErrorPush(&scpi_context, SCPI_ERROR_QUERY_UNTERMINATED);
            }
            return TRUE;
        }
    }

    len = output_wr - output_rd;
    if (len > argp->requestSize) {
        len = argp->requestSize;
    }
    result->data.data_val = output_data + output_rd;
    if (argp->flags & VXI11_FLAG_TERMCHRSET) {
        const char* end = (const char*)memchr(result->data.data_val, argp->termChar, len);
        if (end != NULL) {
            len = (size_t)(end - result->data.data_val) + 1;
            result->reason |= VXI11_REASON_CHR;
        }
    }
    result->data.data_len = (u_int)len;
    output_rd += len;

    if (len == argp->requestSize) {
        result->reason |= VXI11_REASON_REQCNT;
    }
    if (output_rd == output_wr) {
        result->reason |= VXI11_REASON_END;
        output_clear();
    }
    return TRUE;
}

bool_t device_readstb_1_svc(Device_GenericParms* argp, Device_ReadStbResp* result, struct svc_req* rqstp)
{
    device_link_t* link;

    memset(result, 0, sizeof(*result));
    result->error = link_access(argp->lid, argp->flags, argp->lock_timeout, rqstp, &link);
    if (result->error == VXI11_ERROR_NO_ERROR) {
        /* VXI-11.3 RULE B.4.14 */
        result->stb = (u_char)(SCPI_RegGet(&scpi_context, SCPI_REG_STB) & ~STB_SRQ);
        if (rqs) {
            result->stb |= STB_SRQ;
        }
        rqs = FALSE;
    }
    return TRUE;
}

bool_t device_trigger_1_svc(Device_GenericParms* argp, Device_Error* result, struct svc_req* rqstp)
{
    device_link_t* link;

    result->error = link_access(argp->lid, argp->flags, argp->lock_timeout, rqstp, &link);
    if (result->error == VXI11_ERROR_NO_ERROR) {
        /* VXI-11.3 PERMISSION B.4.1 */
        result->error = VXI11_ERROR_OPERATION_NOT_SUPPORTED;
    }
    return TRUE;
}

bool_t device_clear_1_svc(Device_GenericParms* argp, Device_Error* result, struct svc_req* rqstp)
{
    device_link_t* link;

    result->error = link_access(argp->lid, argp->flags, argp->lock_timeout, rqstp, &link);
    if (result->error == VXI11_ERROR_NO_ERROR) {
        /* IEEE 488.2 5.8 */
        SCPI_InputClear(&scpi_context);
        output_clear();
    }
    return TRUE;
}

/* There are no local controls to disable */
bool_t device_remote_1_svc(Device_GenericParms* argp, Device_Error* result, struct svc_req* rqstp)
{
    device_link_t* link;

    result->error = link_access(argp->lid, argp->flags, argp->lock_timeout, rqstp, &link);
    return TRUE;
}

bool_t device_local_1_svc(Device_GenericParms* argp, Device_Error* result, struct svc_req* rqstp)
{
    device_link_t* link;

    result->error = link_access(argp->lid, argp->flags, argp->lock_timeout, rqstp, &link);
    return TRUE;
}

bool_t device_lock_1_svc(Device_LockParms* argp, Device_Error* result, struct svc_req* rqstp)
{
    device_link_t* link;

    result->error = link_access(argp->lid, argp->flags, argp->lock_timeout, rqstp, &link);
    if (result->error == VXI11_ERROR_NO_ERROR) {
        if (lock_owner == link) {
            /* RULE B.6.72 */
            result->error = VXI11_ERROR_DEVICE_LOCKED;
        } else {
            lock_owner = link;
        }
    }
    return TRUE;
}

bool_t device_unlock_1_svc(Device_Link* argp, Device_Error* result, struct svc_req* rqstp)
{
    device_link_t* link = link_get(*argp, rqstp);

    if (link == NULL) {
        result->error = VXI11_ERROR_INVALID_LINK;
    } else if (lock_owner != link) {
        result->error = VXI11_ERROR_NO_LOCK_HELD;
    } else {
        lock_owner = NULL;
        result->error = VXI11_ERROR_NO_ERROR;
    }
    return TRUE;
}

bool_t device_enable_srq_1_svc(Device_EnableSrqParms* argp, Device_Error* result, struct svc_req* rqstp)
{
    device_link_t* link = link_get(argp->lid, rqstp);
    bool_t was_enabled;

    if (link == NULL) {
        result->error = VXI11_ERROR_INVALID_LINK;
        return TRUE;
    }
    was_enabled = link->srq_enabled;
    link->srq_enabled = argp->enable;
    link->handle_len = argp->handle.handle_len;
    if (link->handle_len > 0) {
        memcpy(link->handle, argp->handle.handle_val, link->handle_len);
    }
    /* VXI-11.3 RULE B.4.12 */
    if (!was_enabled && rqs) {
        send_srq(link);
    }
    result->error = VXI11_ERROR_NO_ERROR;
    return TRUE;
}

bool_t device_docmd_1_svc(Device_DocmdParms* argp, Device_DocmdResp* result, struct svc_req* rqstp)
{
    device_link_t* link;

    memset(result, 0, sizeof(*result));
    result->error = link_access(argp->lid, argp->flags, argp->lock_timeout, rqstp, &link);
    if (result->error == VXI11_ERROR_NO_ERROR) {
        /* VXI-11.3 RULE B.4.15 */
        result->error = VXI11_ERROR_OPERATION_NOT_SUPPORTED;
    }
    return TRUE;
}

static CLIENT* intr_channel_open(const Device_RemoteFunc* func)
{
    struct timeval timeout = { INTR_CONNECT_TIMEOUT, 0 };
    struct sockaddr_in addr;
    CLIENT* clnt = NULL;
    int fd = socket(AF_INET, SOCK_STREAM, 0);

    if (fd < 0) {
        return NULL;
    }
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl((uint32_t)func->hostAddr);
    addr.sin_port = htons(func->hostPort);
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
    if (func->hostPort != 0 && connect(fd, (struct sockaddr*)&addr, sizeof(addr)) == 0) {
        clnt = clnttcp_create(&addr, func->progNum, func->progVers, &fd, 0, 0);
    }
    if (clnt == NULL) {
        close(fd);
        return NULL;
    }
    clnt_control(clnt, CLSET_FD_CLOSE, NULL);
    return clnt;
}

bool_t create_intr_chan_1_svc(Device_RemoteFunc* argp, Device_Error* result, struct svc_req* rqstp)
{
    int fd = rqstp->rq_xprt->xp_fd;

    if (intr_channels[fd] != NULL) {
        result->error = VXI11_ERROR_CHANNEL_ALREADY_ESTABLISHED;
    } else if (argp->progFamily != DEVICE_TCP || argp->progNum != DEVICE_INTR
        || argp->progVers != DEVICE_INTR_VERSION) {
        result->error = VXI11_ERROR_OPERATION_NOT_SUPPORTED;
    } else {
        intr_channels[fd] = intr_channel_open(argp);
        result->error = (intr_channels[fd] != NULL) ? VXI11_ERROR_NO_ERROR : VXI11_ERROR_CHANNEL_NOT_ESTABLISHED;
    }
    return TRUE;
}

bool_t destroy_intr_chan_1_svc(void* argp, Device_Error* result, struct svc_req* rqstp)
{
    int fd = rqstp->rq_xprt->xp_fd;
    (void)argp;

    result->error = (intr_channels[fd] != NULL) ? VXI11_ERROR_NO_ERROR : VXI11_ERROR_CHANNEL_NOT_ESTABLISHED;
    intr_channel_close(fd);
    return TRUE;
}

/* Results do not own any memory */
int device_core_1_freeresult(SVCXPRT* transp, xdrproc_t xdr_result, caddr_t result)
{
    (void)transp;
    (void)xdr_result;
    (void)result;
    return TRUE;
}

int device_async_1_freeresult(SVCXPRT* transp, xdrproc_t xdr_result, caddr_t result)
{
    return device_core_1_freeresult(transp, xdr_result, result);
}

/* dispatchers generated by rpcgen */
void device_core_1(struct svc_req* rqstp, SVCXPRT* transp);
void device_async_1(struct svc_req* rqstp, SVCXPRT* transp);

static u_short create_channel(u_long prog, u_long vers, void (*dispatch)(struct svc_req*, SVCXPRT*))
{
    SVCXPRT* transp = svctcp_create(RPC_ANYSOCK, 0, 0);

    if (transp == NULL) {
        fprintf(stderr, "cannot create tcp service.\n");
        exit(1);
    }
    pmap_unset(prog, vers);
    if (!svc_register(transp, prog, vers, dispatch, IPPROTO_TCP)) {
        fprintf(stderr, "unable to register program %lu, is rpcbind running?\n", prog);
        exit(1);
    }
    return transp->xp_port;
}

int main(void)
{
    SCPI_Init(&scpi_context,
        scpi_commands,
        &scpi_interface,
        scpi_units_def,
        SCPI_IDN1, SCPI_IDN2, SCPI_IDN3, SCPI_IDN4,
        scpi_input_buffer, SCPI_INPUT_BUFFER_LENGTH,
        scpi_error_queue_data, SCPI_ERROR_QUEUE_SIZE);

    signal(SIGPIPE, SIG_IGN);
    FD_ZERO(&waiting_fds);

    abort_port = create_channel(DEVICE_ASYNC, DEVICE_ASYNC_VERSION, device_async_1);
    create_channel(DEVICE_CORE, DEVICE_CORE_VERSION, device_core_1);

    for (;;) {
        serve(NULL);
    }
}
