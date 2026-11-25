#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <memory>

#include "test/mocks/common/common_mocks.hh"
#include "test/mocks/event/mocks.hh"

#include "common/core/io/connection.hh"
#include "common/core/io/tcp_listener.hh"
#include "gtest/gtest.h"
#include "liburing.h"

namespace strij::io {
namespace {

class TcpListenerTest : public ::testing::Test {
protected:
  void SetUp() override {
    dispatcher_ = std::make_shared<event::MockDispatcher>();
    EXPECT_CALL(*dispatcher_, PrepareAcceptMultishot(::testing::_, ::testing::_, ::testing::_))
        .Times(1);

    std::fill(fds_.begin(), fds_.end(), -1);
    ASSERT_EQ(0, socketpair(AF_UNIX, SOCK_STREAM, 0, fds_.data()));
  }

  void TearDown() override {
    for (int& fd : fds_) {
      if (fd >= 0) {
        close(fd);
        fd = -1;
      }
    }
  }

  std::shared_ptr<event::MockDispatcher> dispatcher_;
  std::array<int, 2> fds_{-1, -1};
};

// NOLINTBEGIN(modernize-use-trailing-return-type)

TEST_F(TcpListenerTest, AcceptDuringShutdownIsDroppedAndFdClosed) {
  bool factory_called = false;
  TcpListener listener{dispatcher_, 0, [&factory_called](Connection&) -> ProtocolParserPtr {
                         factory_called = true;
                         return std::make_unique<TrivialParser>();
                       }};

  EXPECT_CALL(*dispatcher_, IsShuttingDown()).WillOnce(::testing::Return(true));
  EXPECT_CALL(*dispatcher_,
              PrepareRead(::testing::_, ::testing::_, ::testing::_, ::testing::_, ::testing::_))
      .Times(0);

  listener.HandleCompletion(0, fds_[0], IORING_CQE_F_MORE);

  // The accepted fd is dropped instead of being retained by an inert
  // Connection whose read would never be submitted.
  errno = 0;
  EXPECT_EQ(fcntl(fds_[0], F_GETFD), -1);
  EXPECT_EQ(errno, EBADF);
  EXPECT_FALSE(factory_called);
  fds_[0] = -1;
}

TEST_F(TcpListenerTest, CancelledAcceptDuringShutdownIsIgnored) {
  TcpListener listener{dispatcher_, 0, [](Connection&) -> ProtocolParserPtr {
                         return std::make_unique<TrivialParser>();
                       }};

  EXPECT_CALL(*dispatcher_, IsShuttingDown()).WillOnce(::testing::Return(true));
  EXPECT_CALL(*dispatcher_,
              PrepareRead(::testing::_, ::testing::_, ::testing::_, ::testing::_, ::testing::_))
      .Times(0);

  // Calling close() with -ECANCELED would make the kernel return EBADF and
  // update errno. The shutdown branch must leave errno untouched.
  errno = 0;
  listener.HandleCompletion(0, -ECANCELED, 0);
  EXPECT_EQ(errno, 0);
}

TEST_F(TcpListenerTest, AcceptedConnectionArmsRead) {
  Connection* accepted_connection = nullptr;
  TcpListener listener{dispatcher_, 0,
                       [&accepted_connection](Connection& conn) -> ProtocolParserPtr {
                         accepted_connection = &conn;
                         return std::make_unique<TrivialParser>();
                       }};

  EXPECT_CALL(*dispatcher_, IsShuttingDown()).WillOnce(::testing::Return(false));
  EXPECT_CALL(*dispatcher_, PrepareRead(::testing::_, 0, fds_[0], ::testing::_, 0)).Times(1);

  listener.HandleCompletion(0, fds_[0], IORING_CQE_F_MORE);

  ASSERT_NE(accepted_connection, nullptr);
  accepted_connection->Close();
  fds_[0] = -1;
}

// NOLINTEND(modernize-use-trailing-return-type)

} // namespace
} // namespace strij::io
