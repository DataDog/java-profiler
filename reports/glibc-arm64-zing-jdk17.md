---
layout: default
title: glibc-arm64-zing-jdk17
---

## glibc-arm64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-22 11:16:13 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 8 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 56 |
| Sample Rate | 0.93/sec |
| Health Score | 58% |
| Threads | 11 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797955913 32
1797955918 32
1797955923 32
1797955928 32
1797955933 32
1797955938 32
1797955943 32
1797955948 32
1797955953 32
1797955958 32
1797955963 32
1797955968 32
1797955973 32
1797955978 32
1797955983 32
1797955988 32
1797955993 32
1797955998 32
1797956003 32
1797956008 32
```
</details>

---

