/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include "libraries.h"
#include "os.h"
#include "profiler.h"
#include "safeAccess.h"

#include <signal.h>
#include <sys/mman.h>
#include <unistd.h>

namespace {

// Exit codes of the death-test children, one per failed step.
constexpr int CHILD_OK = 0;
constexpr int CHILD_INSTALLED_EARLY = 1;
constexpr int CHILD_NOT_INSTALLED = 2;
constexpr int CHILD_MMAP_FAILED = 3;
constexpr int CHILD_READ_SUCCEEDED = 4;
constexpr int CHILD_NOT_CHAINED = 5;
constexpr int CHILD_NO_SIGINFO = 6;
constexpr int CHILD_WRONG_HANDLER = 7;
constexpr int CHILD_NO_CHAIN_TARGET = 8;
constexpr int CHILD_SEGV_HANDLER_MISSING = 9;
constexpr int CHILD_BUS_HANDLER_MISSING = 10;

// setupSignalHandlers() looks up the profiler's own code range among the libraries.
int installFaultHandlers() {
  Libraries::instance()->updateSymbols(false);
  if (Profiler::faultHandlersInstalled()) return CHILD_INSTALLED_EARLY;
  Profiler::setupSignalHandlers();
  return Profiler::faultHandlersInstalled() ? CHILD_OK : CHILD_NOT_INSTALLED;
}

const char* unreadablePage() {
  void* page = mmap(nullptr, OS::page_size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  return page == MAP_FAILED ? nullptr : static_cast<const char*>(page);
}

// Runs in the death-test child: installing the handlers cannot be undone.
int installAndReadUnmappedPage() {
  int rc = installFaultHandlers();
  if (rc != CHILD_OK) return rc;
  const char* page = unreadablePage();
  if (page == nullptr) return CHILD_MMAP_FAILED;
  // Without our handler the read faults into the default action and kills the child.
  return SafeAccess::isReadableCString(page, 16) ? CHILD_READ_SUCCEEDED : CHILD_OK;
}

void exitOk(int, siginfo_t*, void*) { _exit(CHILD_OK); }

void installExitOkHandler(int signo) {
  struct sigaction sa = {};
  sa.sa_sigaction = exitOk;
  sa.sa_flags = SA_SIGINFO;
  sigaction(signo, &sa, nullptr);
}

#ifdef __APPLE__
// OS::replaceSigbusHandler() installs its action for both signals on macOS.
constexpr auto EXPECTED_SEGV_HANDLER = Profiler::busHandler;
#else
constexpr auto EXPECTED_SEGV_HANDLER = Profiler::segvHandler;
#endif

bool handlerIs(int signo, void (*expected)(int, siginfo_t*, void*)) {
  struct sigaction sa = {};
  return sigaction(signo, nullptr, &sa) == 0 && (sa.sa_flags & SA_SIGINFO) != 0 &&
         sa.sa_sigaction == expected;
}

// The handler installed before ours stands in for the JVM's. macOS may raise either
// signal for a PROT_NONE page.
int chainUnrecoveredFault() {
  installExitOkHandler(SIGSEGV);
  installExitOkHandler(SIGBUS);
  int rc = installFaultHandlers();
  if (rc != CHILD_OK) return rc;
  // exitOk would end the child on its own, so check that our handlers are actually installed.
  if (!handlerIs(SIGSEGV, EXPECTED_SEGV_HANDLER)) return CHILD_SEGV_HANDLER_MISSING;
  if (!handlerIs(SIGBUS, Profiler::busHandler)) return CHILD_BUS_HANDLER_MISSING;
  const volatile char* page = unreadablePage();
  if (page == nullptr) return CHILD_MMAP_FAILED;
  (void)*page;  // not a SafeAccess read, so only the chained handler can end the child
  return CHILD_NOT_CHAINED;
}

void probeHandler(int, siginfo_t*, void*) {}

int replaceDefaultSigbusHandler() {
  signal(SIGBUS, SIG_DFL);
  SigAction previous = OS::replaceSigbusHandler(probeHandler);
  struct sigaction sa;
  sigaction(SIGBUS, nullptr, &sa);
  if ((sa.sa_flags & SA_SIGINFO) == 0) return CHILD_NO_SIGINFO;
  if (sa.sa_sigaction != probeHandler) return CHILD_WRONG_HANDLER;
  // A null chain target would let an unrecovered SIGBUS return and re-fault forever.
  return previous != nullptr ? CHILD_OK : CHILD_NO_CHAIN_TARGET;
}

}  // namespace

// A SafeAccess read of an unreadable page fails instead of crashing the process.
TEST(FaultHandlerSetupTest, RecoversSafeAccessFault) {
  EXPECT_EXIT(_exit(installAndReadUnmappedPage()), ::testing::ExitedWithCode(CHILD_OK), "");
}

TEST(FaultHandlerSetupTest, ChainsUnrecoveredFault) {
  EXPECT_EXIT(_exit(chainUnrecoveredFault()), ::testing::ExitedWithCode(CHILD_OK), "");
}

// A JVM that leaves SIGBUS at its default must still give our handler a siginfo and a
// chain target.
TEST(FaultHandlerSetupTest, SigbusHandlerGetsSiginfoAndChainTarget) {
  EXPECT_EXIT(_exit(replaceDefaultSigbusHandler()), ::testing::ExitedWithCode(CHILD_OK), "");
}
