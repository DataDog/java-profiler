/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _STDOUT_CAPTURE_H
#define _STDOUT_CAPTURE_H

#include <gtest/gtest.h>

#include <cstdio>
#include <string>
#include <unistd.h>

// Points file descriptor 1 at a pipe for the lifetime of the object, so that
// what TEST_LOG writes can be read back.
class StdoutCapture {
public:
    StdoutCapture() {
        fflush(stdout);
        EXPECT_EQ(0, pipe(_fds));
        _saved = dup(STDOUT_FILENO);
        dup2(_fds[1], STDOUT_FILENO);
    }

    ~StdoutCapture() { restore(); }

    // Restores fd 1 and returns everything written to it meanwhile.
    std::string finish() {
        restore();
        std::string out;
        char buf[4096];
        ssize_t n;
        while ((n = read(_fds[0], buf, sizeof(buf))) > 0) {
            out.append(buf, (size_t)n);
        }
        close(_fds[0]);
        return out;
    }

private:
    int _fds[2] = {-1, -1};
    int _saved = -1;

    void restore() {
        if (_saved >= 0) {
            dup2(_saved, STDOUT_FILENO);
            close(_saved);
            close(_fds[1]);
            _saved = -1;
        }
    }
};

#endif // _STDOUT_CAPTURE_H
