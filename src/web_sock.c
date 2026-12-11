/* The live stream, sent to the agent over a Unix socket. */
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <sys/un.h>

#include "motionsense/config.h"

#include "log.h"
#include "media_internal.h"

// accepted client fd, -1 = no client
static int s_web_sock = -1;
// listening server fd, -1 = not initialized
static int s_web_srv_fd = -1;

/* Called once on first use: bind + listen (non-blocking accept). */
void web_sock_srv_init(void)
{
    unlink(CFG_SOCKET_PATH);

    int srv = socket(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if (srv < 0)
    {
        MS_LOG_ERROR("web_sock: socket: %m\n");
        return;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, CFG_SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (bind(srv, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        MS_LOG_ERROR("web_sock: bind: %m\n");
        close(srv);
        return;
    }
    if (listen(srv, 2) < 0)
    {
        MS_LOG_ERROR("web_sock: listen: %m\n");
        close(srv);
        return;
    }
    s_web_srv_fd = srv;
    MS_LOG_INFO("web_sock: listening on %s\n", CFG_SOCKET_PATH);
}

void web_sock_push(const void *data, size_t len)
{
    if (s_web_srv_fd < 0)
        return;

    /* Try to accept a (re)connecting client. */
    if (s_web_sock < 0)
    {
        int cli = accept(s_web_srv_fd, NULL, NULL);
        if (cli < 0)
            return; /* EAGAIN — no client yet, drop frame */
        MS_LOG_INFO("web_sock: Client connected\n");
        s_web_sock = cli;
    }

    uint32_t n = htonl((uint32_t)len);
    struct iovec iov[2] = {
        {&n, 4},
        {(void *)data, len},
    };
    struct msghdr msg = {.msg_iov = iov, .msg_iovlen = 2};
    if (sendmsg(s_web_sock, &msg, MSG_NOSIGNAL | MSG_DONTWAIT) < 0)
    {
        if (errno == EAGAIN || errno == EWOULDBLOCK)
            return; /* Go is slow — drop this frame, keep connection */
        close(s_web_sock);
        s_web_sock = -1;
        MS_LOG_INFO("web_sock: Client disconnected\n");
    }
}

void web_sock_close(void)
{
    if (s_web_sock >= 0)
    {
        close(s_web_sock);
        s_web_sock = -1;
    }
    if (s_web_srv_fd >= 0)
    {
        close(s_web_srv_fd);
        s_web_srv_fd = -1;
        unlink(CFG_SOCKET_PATH);
    }
}
