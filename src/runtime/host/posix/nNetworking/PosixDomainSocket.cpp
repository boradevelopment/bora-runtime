// Apart of the BORA Source which uses the TAOSU License
// Check LICENSE.md for more information regarding the BORA license.
#include "PosixDomainSocket.h"
#include <sys/un.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <utility>
#include <signal.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <poll.h>

PosixDomainSocket::PosixDomainSocket(std::string path): socket_fd_(-1), is_owner_(true), socket_path_(std::move(path)) {
    PosixDomainSocket::reconnect();
}

PosixDomainSocket::~PosixDomainSocket() {
    PosixDomainSocket::close();
}

int PosixDomainSocket::get_pid() const
{
    if (socket_fd_ < 0)
    {
        return 0;
    }

    ucred cred{};
    socklen_t len = sizeof(cred);

    if (::getsockopt(socket_fd_, SOL_SOCKET, SO_PEERCRED, &cred, &len) != 0)
    {
        return 0;
    }

    if (len != sizeof(cred))
    {
        return 0;
    }

    return cred.pid;
}

bool PosixDomainSocket::send(const void *data, size_t size) {
    if (socket_fd_ == -1 || data == nullptr || size == 0) {
        return false;
    }

    while (true) {
        ssize_t n = ::send(socket_fd_, data, size, 0);

        if (n >= 0) {
            return true;
        }

        int err = errno;
        if (err == EINTR) {
            continue; // Interrupted by a signal, safe to retry the whole send
        }

        if (err == EPIPE || err == ECONNRESET) {
            close();
        }

        return false;
    }
}

ssize_t PosixDomainSocket::receive(void *buffer, size_t size) {
    if (socket_fd_ == -1 || buffer == nullptr || size == 0) {
        return -1;
    }

    pollfd pfd;
    pfd.fd = socket_fd_;
    pfd.events = POLLIN;

    while (true) {
        int ret = ::poll(&pfd, 1, 100);

        if (socket_fd_ == -1) return 0;

        if (ret < 0) {
            if (errno == EINTR) continue;
            return -1; // Error or interrupted
        }

        if (ret == 0) {
            return 0;
        }

        if (pfd.revents & POLLIN) {
            ssize_t n = ::recv(socket_fd_, buffer, size, 0);
            if (n < 0) {
                if (errno == EINTR) continue;
                return -1;
            }
            if (n == 0) {
                close();
                return 0;
            }
            return n;
        }

        if (pfd.revents & (POLLHUP | POLLERR)) {
            return -1;
        }
    }
}

bool PosixDomainSocket::send_fd(int fd, const void *data, size_t size) {
    if (socket_fd_ == -1 || fd < 0) {
        return false;
    }

    struct msghdr msg;
    std::memset(&msg, 0, sizeof(msg));

    struct iovec iov[1];
    char dummy = 0;
    if (data == nullptr || size == 0) {
        iov[0].iov_base = &dummy;
        iov[0].iov_len = 1;
    } else {
        iov[0].iov_base = const_cast<void*>(data);
        iov[0].iov_len = size;
    }
    msg.msg_iov = iov;
    msg.msg_iovlen = 1;

    char cmsg_buf[CMSG_SPACE(sizeof(int))];
    std::memset(cmsg_buf, 0, sizeof(cmsg_buf));

    msg.msg_control = cmsg_buf;
    msg.msg_controllen = sizeof(cmsg_buf);

    struct cmsghdr* cmsg = CMSG_FIRSTHDR(&msg);
    cmsg->cmsg_level = SOL_SOCKET;
    cmsg->cmsg_type = SCM_RIGHTS;
    cmsg->cmsg_len = CMSG_LEN(sizeof(int));

    std::memcpy(CMSG_DATA(cmsg), &fd, sizeof(int));

    while (true) {
        ssize_t n = ::sendmsg(socket_fd_, &msg, 0);
        if (n != -1) {
            return true;
        }

        int err = errno;
        if (err == EINTR) continue;

        std::cerr << "sendmsg failed: " << std::strerror(err)
                << " (errno: " << err << ")" << std::endl;
        return false;
    }
}

int PosixDomainSocket::receive_fd(void *data_out, size_t max_size, size_t *received_size) {
    if (socket_fd_ == -1) {
        return -1;
    }

    struct msghdr msg;
    std::memset(&msg, 0, sizeof(msg));

    struct iovec iov[1];
    char dummy;
    if (data_out == nullptr || max_size == 0) {
        iov[0].iov_base = &dummy;
        iov[0].iov_len = 1;
    } else {
        iov[0].iov_base = data_out;
        iov[0].iov_len = max_size;
    }
    msg.msg_iov = iov;
    msg.msg_iovlen = 1;

    char cmsg_buf[CMSG_SPACE(sizeof(int))];
    std::memset(cmsg_buf, 0, sizeof(cmsg_buf));
    msg.msg_control = cmsg_buf;
    msg.msg_controllen = sizeof(cmsg_buf);
    ssize_t n = 0;

    while (true) {
        n = ::recvmsg(socket_fd_, &msg, 0);
        if (n >= 0) {
            break;
        }

        int err = errno;
        if (err == EINTR) continue;

        std::cerr << "recvmsg failed: " << std::strerror(err) << " (errno: " << err << ")" << std::endl;
        return -1;
    }

    if (received_size != nullptr) {
        if (data_out == nullptr || max_size == 0) {
            *received_size = 0;
        } else {
            *received_size = static_cast<size_t>(n);
        }
    }

    int received_fd = -1;
    struct cmsghdr* cmsg = CMSG_FIRSTHDR(&msg);
    if (cmsg != nullptr && cmsg->cmsg_level == SOL_SOCKET && cmsg->cmsg_type == SCM_RIGHTS) {
        std::memcpy(&received_fd, CMSG_DATA(cmsg), sizeof(int));
    }

    return received_fd;
}

bool PosixDomainSocket::isConnected() const {
    return socket_fd_ != -1;
}

void PosixDomainSocket::close() {
    if (is_owner_ && socket_fd_ != -1) {
        if (epoll_fd_ != -1) ::close(epoll_fd_);
        shutdown(socket_fd_, SHUT_RDWR);
        ::close(socket_fd_);
    }
    socket_fd_ = -1;
    epoll_fd_ = -1;
}

bool PosixDomainSocket::reconnect() {
    signal(SIGPIPE, SIG_IGN);
    int sock = socket(AF_UNIX, SOCK_SEQPACKET, 0);
    if (sock == -1) {
        return false;
    }
    const int flags = ::fcntl(sock, F_GETFD);
    if (flags < 0)
    {
        return false;
    }
    ::fcntl(sock, F_SETFD, flags | FD_CLOEXEC);
    struct sockaddr_un addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    if (socket_path_.length() >= sizeof(addr.sun_path)) {
        ::close(sock);
        return false;
    }
    std::strncpy(addr.sun_path, socket_path_.c_str(), sizeof(addr.sun_path) - 1);

    if (connect(sock, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) == -1) {
        ::close(sock);
        return false;
    }

    setsockopt(sock, SOL_SOCKET, SO_RCVBUF, &DOMAIN_SOCKET_BUFFER_SIZE, sizeof(DOMAIN_SOCKET_BUFFER_SIZE));
    setsockopt(sock, SOL_SOCKET, SO_SNDBUF, &DOMAIN_SOCKET_BUFFER_SIZE, sizeof(DOMAIN_SOCKET_BUFFER_SIZE));
    ::fcntl(socket_fd_, F_SETFL, O_NONBLOCK);
    socket_fd_ = sock;
    return true;
}

const std::string & PosixDomainSocket::get_path() const {
    return socket_path_;
}

bool PosixDomainSocket::create_pair(std::unique_ptr<IDomainSocket> sockets[2]) {
    int sv[2];
    if (socketpair(AF_UNIX, SOCK_SEQPACKET, 0, sv) == -1) return false;
    sockets[0] = std::make_unique<PosixDomainSocket>(sv[0]);
    sockets[1] = std::make_unique<PosixDomainSocket>(sv[1]);
    return true;
}

PosixDomainSocketServer::PosixDomainSocketServer(const std::string &path): server_fd_(-1), socket_path_(path) {

    server_fd_ = socket(AF_UNIX, SOCK_SEQPACKET, 0);
    const int flags = ::fcntl(server_fd_, F_GETFD);
    if (flags < 0)
    {
        return;
    }
    ::fcntl(server_fd_, F_SETFD, flags | FD_CLOEXEC);
    if (server_fd_ == -1) return;
    unlink(path.c_str());
    struct sockaddr_un addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;

    if (path.length() >= sizeof(addr.sun_path)) {
        ::close(server_fd_);
        server_fd_ = -1;
        return;
    }
    std::strncpy(addr.sun_path, path.c_str(), sizeof(addr.sun_path) - 1);

    if (bind(server_fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) == -1) {
        ::close(server_fd_);
        server_fd_ = -1;
        return;
    }

    chmod(path.c_str(), 0666);

    if (listen(server_fd_, SOMAXCONN) == -1) {
        ::close(server_fd_);
        server_fd_ = -1;
    }
}

PosixDomainSocketServer::~PosixDomainSocketServer() {
    PosixDomainSocketServer::close();
}

bool PosixDomainSocketServer::isListening() const {
    return server_fd_ != -1;
}

std::unique_ptr<IDomainSocket> PosixDomainSocketServer::accept() {
    if (server_fd_ == -1) return nullptr;

    struct sockaddr_un client_addr{};
    socklen_t client_len = sizeof(client_addr);

    int client_fd = ::accept(server_fd_, reinterpret_cast<struct sockaddr*>(&client_addr), &client_len);
    if (client_fd == -1) {
        return nullptr;
    }

    setsockopt(client_fd, SOL_SOCKET, SO_RCVBUF, &DOMAIN_SOCKET_BUFFER_SIZE, sizeof(DOMAIN_SOCKET_BUFFER_SIZE));
    setsockopt(client_fd, SOL_SOCKET, SO_SNDBUF, &DOMAIN_SOCKET_BUFFER_SIZE, sizeof(DOMAIN_SOCKET_BUFFER_SIZE));
    ::fcntl(server_fd_, F_SETFL, O_NONBLOCK);

    return std::make_unique<PosixDomainSocket>(client_fd, true);
}

void PosixDomainSocketServer::close() {
    if (server_fd_ != -1) {
        shutdown(server_fd_, SHUT_RDWR);
        ::close(server_fd_);
        server_fd_ = -1;
        unlink(socket_path_.c_str());
    }
}
