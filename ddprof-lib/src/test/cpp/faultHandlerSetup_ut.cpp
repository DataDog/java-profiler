/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include "libraries.h"
#include "os.h"
#include "profiler.h"
#include "safeAccess.h"
#include "vmEntry.h"

#include <sys/mman.h>
#include <unistd.h>

class VMTestAccessor {
 public:
  static void pretendZing() {
    VM::_hotspot = false;
    VM::_openj9 = false;
    VM::_zing = true;
  }
};

namespace {

// Exit codes of the death-test child, one per failed step.
constexpr int CHILD_OK = 0;
constexpr int CHILD_INSTALLED_EARLY = 1;
constexpr int CHILD_NOT_INSTALLED = 2;
constexpr int CHILD_MMAP_FAILED = 3;
constexpr int CHILD_READ_SUCCEEDED = 4;

// Runs in the death-test child: installing the handlers cannot be undone.
int installOnZingAndReadUnmappedPage() {
  VMTestAccessor::pretendZing();
  // setupSignalHandlers() looks up the profiler's own code range among the libraries.
  Libraries::instance()->updateSymbols(false);
  if (Profiler::faultHandlersInstalled()) return CHILD_INSTALLED_EARLY;
  Profiler::setupSignalHandlers();
  if (!Profiler::faultHandlersInstalled()) return CHILD_NOT_INSTALLED;

  void* page = mmap(nullptr, OS::page_size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (page == MAP_FAILED) return CHILD_MMAP_FAILED;
  // Without our handler the read faults into the default action and kills the child.
  return SafeAccess::isReadableCString(static_cast<const char*>(page), 16) ? CHILD_READ_SUCCEEDED
                                                                          : CHILD_OK;
}

}  // namespace

// This binary never runs setupSignalHandlers() outside the death-test child.
TEST(FaultHandlerSetupTest, NotInstalledBeforeSetup) {
  EXPECT_FALSE(Profiler::faultHandlersInstalled());
}

// Zing gets the handlers too, so a SafeAccess read of an unreadable page fails
// instead of crashing the process.
TEST(FaultHandlerSetupTest, RecoversSafeAccessFaultOnZing) {
  EXPECT_EXIT(_exit(installOnZingAndReadUnmappedPage()), ::testing::ExitedWithCode(CHILD_OK), "");
}
